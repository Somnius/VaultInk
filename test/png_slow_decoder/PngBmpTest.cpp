#include <PngToBmpConverter.h>
#include <Print.h>
#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {
constexpr uint32_t WIDTH = 16;
constexpr uint32_t HEIGHT = 4;

class Output final : public Print {
 public:
  std::vector<uint8_t> bytes;
  size_t write(uint8_t value) override { return write(&value, 1); }
  size_t write(const uint8_t* data, size_t count) override {
    bytes.insert(bytes.end(), data, data + count);
    return count;
  }
};

void put32(std::vector<uint8_t>& out, const uint32_t value) {
  for (int shift = 24; shift >= 0; shift -= 8) out.push_back(static_cast<uint8_t>(value >> shift));
}

void chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
  put32(out, static_cast<uint32_t>(data.size()));
  out.insert(out.end(), type, type + 4);
  out.insert(out.end(), data.begin(), data.end());
  put32(out, 0);  // the converter skips CRCs
}

// An all-zero image in one stored deflate block.
std::vector<uint8_t> png(const uint8_t depth, const uint8_t colorType) {
  std::vector<uint8_t> out = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
  std::vector<uint8_t> ihdr;
  put32(ihdr, WIDTH);
  put32(ihdr, HEIGHT);
  ihdr.insert(ihdr.end(), {depth, colorType, 0, 0, 0});
  chunk(out, "IHDR", ihdr);
  if (colorType == 3) chunk(out, "PLTE", {0, 0, 0, 255, 255, 255});
  const uint32_t channels = colorType == 2 ? 3 : colorType == 4 ? 2 : colorType == 6 ? 4 : 1;
  const uint16_t raw = static_cast<uint16_t>(HEIGHT * (1 + (WIDTH * channels * depth + 7) / 8));
  const uint16_t inverse = static_cast<uint16_t>(~raw);
  std::vector<uint8_t> idat = {0x78,
                               0x01,
                               0x01,
                               static_cast<uint8_t>(raw),
                               static_cast<uint8_t>(raw >> 8),
                               static_cast<uint8_t>(inverse),
                               static_cast<uint8_t>(inverse >> 8)};
  idat.resize(idat.size() + raw);
  put32(idat, static_cast<uint32_t>(raw) << 16 | 1);  // Adler-32 of `raw` zero bytes
  chunk(out, "IDAT", idat);
  chunk(out, "IEND", {});
  return out;
}

bool convert(const uint8_t depth, const uint8_t colorType, Output& out) {
  const auto path =
      std::filesystem::temp_directory_path() /
      (std::string("crosspoint-png-bmp-") + ::testing::UnitTest::GetInstance()->current_test_info()->name() + ".png");
  {
    const auto bytes = png(depth, colorType);
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  }
  HalFile file;
  EXPECT_TRUE(file.open(path.c_str(), "rb"));
  const bool ok = PngToBmpConverter::pngFileTo1BitBmpStreamWithSize(file, out, 8, 8);
  file.close();
  std::filesystem::remove(path);
  return ok;
}

bool allowed(const int depth, const int colorType) {
  if (depth == 8) return true;
  if (depth == 16) return colorType != 3;
  return (depth == 1 || depth == 2 || depth == 4) && (colorType == 0 || colorType == 3);
}

TEST(PngBmpTest, ConvertsOnlyBitDepthsThePngFormatAllows) {
  for (const uint8_t colorType : {0, 2, 3, 4, 6}) {
    for (int depth = 0; depth <= 17; ++depth) {
      SCOPED_TRACE("type " + std::to_string(colorType) + " depth " + std::to_string(depth));
      Output out;
      const bool ok = convert(static_cast<uint8_t>(depth), colorType, out);
      EXPECT_EQ(ok, allowed(depth, colorType));
      EXPECT_EQ(out.bytes.empty(), !ok);
    }
  }
}
}  // namespace
