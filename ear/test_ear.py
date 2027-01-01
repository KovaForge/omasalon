# The speech helper with sound files in place of the microphone.
# EAR is the built helper, EAR_MODEL the unpacked model with silero_vad.onnx, and EAR_CLIPS a folder with two
# sentences as 16 kHz mono WAV, made by a speech program and not kept in this repository:
# yellow.wav  "I'd love my hair brushed and colored yellow, please."
# shorter.wav "Could you make my hair a little shorter? Snip, snip!"

import array
import os
import re
import subprocess
import tempfile
import unittest
import wave

HELPER = os.environ['EAR']
MODEL = os.environ['EAR_MODEL']
CLIPS = os.environ['EAR_CLIPS']
RATE = 16000


def sound(name):
    with wave.open(os.path.join(CLIPS, name + '.wav')) as w:
        return array.array('h', w.readframes(w.getnframes()))


def quiet(seconds):
    return array.array('h', bytes(int(seconds * RATE) * 2))


def to_last_sound(samples):
    """The file stops a twentieth of a second after the last word, as when the button is let go at once."""
    end = len(samples)
    while end and abs(samples[end - 1]) < 100:
        end -= 1
    return samples[:end] + quiet(0.05)


def words(text):
    # "I'd love" is also heard as "I love": either is right.
    return ['i' if w == "i'd" else w for w in re.findall(r"[a-z']+", text.lower())]


YELLOW = words("I'd love my hair brushed and colored yellow, please")
SHORTER = words("Could you make my hair a little shorter? Snip, snip")


class Ear(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.empty = os.path.join(self.folder.name, 'empty')
        os.mkdir(self.empty)

    def tearDown(self):
        self.folder.cleanup()

    def file(self, samples):
        path = os.path.join(self.folder.name, 'in.wav')
        with wave.open(path, 'wb') as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(RATE)
            w.writeframes(samples.tobytes())
        return path

    def run_helper(self, samples, commands='hold\n', model=MODEL):
        """What the helper says, without the loudness lines, and how it ends."""
        env = dict(os.environ, HOME=self.empty, TMPDIR=self.empty)
        done = subprocess.run([HELPER, '--model', model, '--file', self.file(samples)], input=commands,
                              capture_output=True, text=True, timeout=60, cwd=self.empty, env=env)
        return [line for line in done.stdout.splitlines() if not line.startswith('level ')], done.returncode

    def heard(self, samples, commands='hold\n'):
        said, code = self.run_helper(samples, commands)
        self.assertEqual(code, 0)
        self.assertEqual(said[:2], ['ready', 'listening'])
        self.assertEqual(len(said), 3, said)
        return said[2]

    def test_whole_endings(self):
        for name, sentence in (('yellow', YELLOW), ('shorter', SHORTER)):
            for command in ('hold', 'tap'):
                with self.subTest(name=name, command=command):
                    text = self.heard(to_last_sound(sound(name)), command + '\n')
                    self.assertEqual(words(text[len('text '):]), sentence)

    def test_silence(self):
        for command in ('hold', 'tap'):
            with self.subTest(command=command):
                self.assertEqual(self.heard(quiet(6), command + '\n'), 'nothing')

    def test_cancel(self):
        said, code = self.run_helper(sound('yellow'), 'hold\ncancel\n')
        self.assertEqual((said, code), (['ready', 'listening'], 0))
        # and nothing of it is left for the next press
        said, _ = self.run_helper(sound('yellow'), 'hold\ncancel\nhold\n')
        self.assertEqual(said[:3], ['ready', 'listening', 'listening'])
        self.assertEqual(words(said[3][len('text '):]), YELLOW)

    def test_missing_model(self):
        said, code = self.run_helper(quiet(1), model=self.empty)
        self.assertEqual((said, code), (['error model'], 1))

    def test_limit_in_speech(self):
        talk = sound('yellow') + sound('shorter') + sound('yellow') + sound('shorter')
        spoken = YELLOW + SHORTER + YELLOW + SHORTER
        # The limit falls at a different place in the third sentence each time.
        for tenths in range(0, 30, 4):
            with self.subTest(tenths=tenths):
                got = words(self.heard(quiet(tenths / 10) + talk)[len('text '):])
                self.assertEqual(got, spoken[:len(got)])  # whole words, and the right ones
                self.assertGreaterEqual(len(got), len(YELLOW + SHORTER))
                self.assertLess(len(got), len(YELLOW + SHORTER + YELLOW) + 1)

    def test_limit_in_quiet_keeps_every_word(self):
        text = self.heard(sound('yellow') + quiet(12))
        self.assertEqual(words(text[len('text '):]), YELLOW)

    def test_no_network(self):
        with subprocess.Popen([HELPER, '--model', MODEL], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                              text=True) as helper:
            try:
                self.assertEqual(helper.stdout.readline(), 'ready\n')
                with open(f'/proc/{helper.pid}/net/dev') as f:
                    devices = [line.split(':')[0].strip() for line in f if ':' in line]
                self.assertEqual(devices, ['lo'])  # a network of its own with nothing in it
                with open(f'/proc/{helper.pid}/net/route') as f:
                    self.assertEqual(len(f.read().splitlines()[1:]), 0)  # and no way out of it
            finally:
                helper.stdin.close()
                helper.wait(timeout=30)

    def test_no_network_of_its_own_no_start(self):
        # Where no namespaces may be made, it must end and not listen with the network in reach.
        none = 'echo 0 > /proc/sys/user/max_user_namespaces && exec "$0" --model "$1"'
        done = subprocess.run(['unshare', '-Ur', 'sh', '-c', none, HELPER, MODEL], input='hold\n',
                              capture_output=True, text=True, timeout=60)
        self.assertEqual((done.stdout, done.returncode), ('error network\n', 1))

    def test_leaves_no_file(self):
        self.heard(sound('yellow'))
        self.assertEqual(os.listdir(self.empty), [])
        self.assertEqual(sorted(os.listdir(self.folder.name)), ['empty', 'in.wav'])


if __name__ == '__main__':
    unittest.main()
