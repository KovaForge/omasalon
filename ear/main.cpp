// omasalon-ear: speech to text on the device, for OmaSalon.
//
// In, one command a line: hold, tap, stop, cancel. `tap` during a hold turns it into a tap: a button that was let
// go at once was tapped, and that is only known then.
// Out: ready, listening, level 0..9, text WORDS, nothing, error CODE.
// It has no network, writes no file and never puts words on the error output.

#include <pipewire/pipewire.h>
#include <sherpa-onnx/c-api/c-api.h>
#include <spa/param/audio/format-utils.h>

#include <poll.h>
#include <sched.h>
#include <signal.h>
#include <string.h>
#include <sys/prctl.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace {

constexpr int kRate = 16000;
constexpr int kMax = 10 * kRate;        // everything ends at 10 s
constexpr int kPiece = kRate / 10;      // 100 ms
constexpr int kTail = kRate * 3 / 2;    // quiet added after the last word, or the model drops its end
constexpr int kWindow = 512;            // of the speech detector
constexpr int kQuiet = kRate * 8 / 10;  // tap: this long without speech ends it
constexpr int kNobody = 4 * kRate;      // tap: nobody speaks

// The one place the sound lives. Wiped after each use.
float sound[kMax];
std::atomic<int> filled{0};
std::atomic<bool> broken{false};

void say(const std::string &line) {
  fputs(line.c_str(), stdout);
  fputc('\n', stdout);
  fflush(stdout);
}

void wipe() {
  explicit_bzero(sound, sizeof sound);
  filled = 0;
}

// The microphone. It exists only between start() and stop().
struct Mic {
  pw_thread_loop *loop = nullptr;
  pw_stream *stream = nullptr;
  pw_stream_events events{};

  static void process(void *data) {
    auto *mic = static_cast<Mic *>(data);
    pw_buffer *b = pw_stream_dequeue_buffer(mic->stream);
    if (!b)
      return;
    const spa_data &d = b->buffer->datas[0];
    if (d.data && d.chunk->offset <= d.maxsize) {
      const uint32_t bytes = std::min(d.chunk->size, d.maxsize - d.chunk->offset);
      const int at = filled.load();
      const int n = std::min<int>(bytes / sizeof(float), kMax - at);
      memcpy(sound + at, static_cast<const char *>(d.data) + d.chunk->offset, n * sizeof(float));
      filled.store(at + n);
    }
    pw_stream_queue_buffer(mic->stream, b);
  }

  static void changed(void *, pw_stream_state, pw_stream_state now, const char *) {
    if (now == PW_STREAM_STATE_ERROR)
      broken = true;
  }

  bool start() {
    loop = pw_thread_loop_new("ear", nullptr);
    if (!loop)
      return false;
    events.version = PW_VERSION_STREAM_EVENTS;
    events.process = process;
    events.state_changed = changed;
    stream = pw_stream_new_simple(
        pw_thread_loop_get_loop(loop), "OmaSalon",
        pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY, "Capture",
                          PW_KEY_MEDIA_ROLE, "Communication", nullptr),
        &events, this);
    if (!stream)
      return false;
    uint8_t room[1024];
    spa_pod_builder builder = SPA_POD_BUILDER_INIT(room, sizeof room);
    spa_audio_info_raw info{};
    info.format = SPA_AUDIO_FORMAT_F32;
    info.rate = kRate;
    info.channels = 1;
    const spa_pod *params[1] = {spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &info)};
    const auto flags = static_cast<pw_stream_flags>(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS |
                                                    PW_STREAM_FLAG_RT_PROCESS);
    if (pw_stream_connect(stream, PW_DIRECTION_INPUT, PW_ID_ANY, flags, params, 1) < 0)
      return false;
    return pw_thread_loop_start(loop) == 0;
  }

  void stop() {
    if (loop)
      pw_thread_loop_stop(loop);
    if (stream)
      pw_stream_destroy(stream);
    if (loop)
      pw_thread_loop_destroy(loop);
    stream = nullptr;
    loop = nullptr;
  }
};

// One press of the button.
struct Listening {
  const SherpaOnnxOnlineRecognizer *recognizer;
  const SherpaOnnxOnlineStream *stream = nullptr;
  const SherpaOnnxVoiceActivityDetector *detector = nullptr;
  bool tapped = false;
  int heard = 0;    // samples given to the recognizer
  int watched = 0;  // samples given to the speech detector
  int voice = -1;   // where speech was last found

  void feed(const float *samples, int n) {
    SherpaOnnxOnlineStreamAcceptWaveform(stream, kRate, samples, n);
    while (SherpaOnnxIsOnlineStreamReady(recognizer, stream))
      SherpaOnnxDecodeOnlineStream(recognizer, stream);
  }

  void silence(int n) {
    static const float zeros[kPiece] = {};
    for (; n > 0; n -= kPiece)
      feed(zeros, std::min(n, kPiece));
  }

  // Takes in what has arrived, a piece at a time.
  void take(bool all) {
    const int end = filled.load();
    while (end - heard >= kPiece || (all && end > heard)) {
      const int n = std::min(end - heard, kPiece);
      float power = 0;
      for (int i = 0; i < n; ++i)
        power += sound[heard + i] * sound[heard + i];
      const float db = 10 * std::log10(power / n + 1e-10f);
      say("level " + std::to_string(std::clamp(static_cast<int>((db + 50) / 4.5f), 0, 9)));
      feed(sound + heard, n);
      heard += n;
      for (; watched + kWindow <= heard; watched += kWindow) {
        SherpaOnnxVoiceActivityDetectorAcceptWaveform(detector, sound + watched, kWindow);
        if (SherpaOnnxVoiceActivityDetectorDetected(detector))
          voice = watched + kWindow;
      }
      if (done())
        return;
    }
  }

  // The limit fell while somebody was still speaking: the last word may be only half there.
  bool cut() const { return heard >= kMax && voice >= heard - 2 * kPiece; }

  bool done() const {
    if (heard >= kMax)
      return true;
    if (!tapped)
      return false;
    return voice < 0 ? heard >= kNobody : heard - voice >= kQuiet;
  }

  std::string words() {
    silence(kTail);
    SherpaOnnxOnlineStreamInputFinished(stream);
    while (SherpaOnnxIsOnlineStreamReady(recognizer, stream))
      SherpaOnnxDecodeOnlineStream(recognizer, stream);
    const SherpaOnnxOnlineRecognizerResult *result = SherpaOnnxGetOnlineStreamResult(recognizer, stream);
    std::string text = result && result->text ? result->text : "";
    SherpaOnnxDestroyOnlineRecognizerResult(result);
    for (char &c : text)
      if (static_cast<unsigned char>(c) < ' ')
        c = ' ';
    const size_t from = text.find_first_not_of(' ');
    if (from == std::string::npos)
      return "";
    text = text.substr(from, text.find_last_not_of(' ') - from + 1);
    if (cut()) { // then the last word goes, whole or not
      const size_t space = text.find_last_of(' ');
      text.resize(space == std::string::npos ? 0 : text.find_last_not_of(" ,", space) + 1);
    }
    return text;
  }
};

// A 16 kHz mono WAV, for tests, in place of the microphone.
bool readWave(const std::string &path) {
  const SherpaOnnxWave *wave = SherpaOnnxReadWave(path.c_str());
  if (!wave)
    return false;
  const bool usable = wave->sample_rate == kRate;
  if (usable) {
    const int n = std::min<int>(wave->num_samples, kMax);
    memcpy(sound, wave->samples, n * sizeof(float));
    filled = n;
  }
  SherpaOnnxFreeWave(wave);
  return usable;
}

std::string ownFolder() {
  char path[4096];
  const ssize_t n = readlink("/proc/self/exe", path, sizeof path - 1);
  const std::string exe(path, n > 0 ? n : 0);
  return exe.substr(0, exe.rfind('/'));
}

}  // namespace

int main(int argc, char **argv) {
  // First of all: no crash dump with sound in it, and no network. This has to
  // happen while there is only one thread.
  prctl(PR_SET_DUMPABLE, 0);
  if (unshare(CLONE_NEWUSER | CLONE_NEWNET) != 0) {
    say("error network");
    return 1;
  }
  // The game stops this program while the device is hot. Stopped, it must not outlive the game.
  prctl(PR_SET_PDEATHSIG, SIGKILL);

  std::string model, file;
  for (int i = 1; i + 1 < argc; i += 2) {
    const std::string name = argv[i];
    if (name == "--model")
      model = argv[i + 1];
    else if (name == "--file")
      file = argv[i + 1];
  }
  if (model.empty())
    model = ownFolder() + "/ear-model";

  const std::string encoder = model + "/encoder.onnx", decoder = model + "/decoder.onnx",
                    joiner = model + "/joiner.onnx", tokens = model + "/tokens.txt",
                    speech = model + "/silero_vad.onnx";
  for (const std::string *needed : {&encoder, &decoder, &joiner, &tokens, &speech})
    if (access(needed->c_str(), R_OK) != 0) {
      say("error model");
      return 1;
    }

  SherpaOnnxOnlineRecognizerConfig config{};
  config.feat_config.sample_rate = kRate;
  config.feat_config.feature_dim = 80;
  config.model_config.transducer.encoder = encoder.c_str();
  config.model_config.transducer.decoder = decoder.c_str();
  config.model_config.transducer.joiner = joiner.c_str();
  config.model_config.tokens = tokens.c_str();
  config.model_config.num_threads = 1;
  config.model_config.provider = "cpu";
  config.decoding_method = "greedy_search";
  SherpaOnnxVadModelConfig vad{};
  vad.silero_vad.model = speech.c_str();
  vad.silero_vad.threshold = 0.5f;
  vad.silero_vad.min_silence_duration = 0.1f;
  vad.silero_vad.min_speech_duration = 0.1f;
  vad.silero_vad.window_size = kWindow;
  vad.silero_vad.max_speech_duration = 10;
  vad.sample_rate = kRate;
  vad.num_threads = 1;
  vad.provider = "cpu";

  const SherpaOnnxOnlineRecognizer *recognizer = SherpaOnnxCreateOnlineRecognizer(&config);
  if (!recognizer) {
    say("error model");
    return 1;
  }
  pw_init(nullptr, nullptr);
  say("ready");

  Mic mic;
  Listening now{recognizer};
  bool listening = false;
  std::chrono::steady_clock::time_point began;
  std::string typed;

  // Ends a press. The microphone is gone before any text is written.
  auto end = [&](bool wanted, const char *fault) {
    mic.stop();
    std::string text;
    if (wanted) {
      now.take(true);
      if (!(now.tapped && now.voice < 0))
        text = now.words();
    }
    SherpaOnnxDestroyOnlineStream(now.stream);
    SherpaOnnxDestroyVoiceActivityDetector(now.detector);
    now = Listening{recognizer};
    listening = false;
    wipe();
    if (fault)
      say(std::string("error ") + fault);
    else if (wanted)
      say(text.empty() ? "nothing" : "text " + text);
    explicit_bzero(text.data(), text.size());
  };

  for (;;) {
    pollfd in{STDIN_FILENO, POLLIN, 0};
    if (poll(&in, 1, listening ? 20 : -1) > 0) {
      char bytes[256];
      const ssize_t n = read(STDIN_FILENO, bytes, sizeof bytes);
      if (n <= 0)
        break;
      typed.append(bytes, n);
    }
    for (size_t at; (at = typed.find('\n')) != std::string::npos;) {
      const std::string command = typed.substr(0, at);
      typed.erase(0, at + 1);
      if ((command == "hold" || command == "tap") && !listening) {
        wipe();
        broken = false;
        now.tapped = command == "tap";
        now.stream = SherpaOnnxCreateOnlineStream(recognizer);
        now.detector = SherpaOnnxCreateVoiceActivityDetector(&vad, 12);
        if (!now.stream || !now.detector) {
          say("error model");
          return 1;
        }
        now.silence(kRate * 3 / 10);
        listening = true;
        began = std::chrono::steady_clock::now();
        if (file.empty() ? !mic.start() : !readWave(file)) {
          end(false, file.empty() ? "microphone" : "file");
          continue;
        }
        say("listening");
      } else if (command == "tap" && listening) {
        now.tapped = true;
      } else if (command == "stop" && listening) {
        end(true, nullptr);
      } else if (command == "cancel" && listening) {
        end(false, nullptr);
      }
    }
    if (typed.size() > 64)
      typed.clear();
    if (!listening)
      continue;
    const bool late = std::chrono::steady_clock::now() - began > std::chrono::seconds(11);
    if (broken || (late && filled == 0)) {
      end(false, "microphone");
      continue;
    }
    now.take(false);
    // A file is all there at once: it ends where it ends.
    if (now.done() || late || (!file.empty() && filled - now.heard < kPiece))
      end(true, nullptr);
  }

  if (listening)
    end(false, nullptr);
  SherpaOnnxDestroyOnlineRecognizer(recognizer);
  pw_deinit();
  return 0;
}
