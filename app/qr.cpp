#include "qr.h"
#include <ZXing/ReadBarcode.h>

QString readQr(const uint8_t *grey, int width, int height, int stride) {
    const ZXing::ImageView view(grey, width, height, ZXing::ImageFormat::Lum, stride);
    const auto code = ZXing::ReadBarcode(view, ZXing::ReaderOptions()
                                                   .setFormats(ZXing::BarcodeFormat::QRCodeModel2)
                                                   .setTextMode(ZXing::TextMode::Plain)
                                                   .setMaxNumberOfSymbols(1));
    if (!code.isValid())
        return {};
    const std::string text = code.text();
    return text.size() > 4096 ? QString() : QString::fromUtf8(text.data(), qsizetype(text.size()));
}
