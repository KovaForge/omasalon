#pragma once
// A QR code in a grey picture.
#include <QString>
#include <cstdint>

QString readQr(const uint8_t *grey, int width, int height, int stride); // empty if there is none
