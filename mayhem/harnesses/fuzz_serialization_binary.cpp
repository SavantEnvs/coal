// coal::serialization::loadFromBuffer (Boost binary archive) of shared_ptr<CollisionGeometry>.
#include "fuzz_serialization.h"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  boost::asio::streambuf buf;
  std::ostream os(&buf);
  os.write(reinterpret_cast<const char*>(data), (std::streamsize)size);
  try {
    std::shared_ptr<coal::CollisionGeometry> g;
    coal::serialization::loadFromBuffer(g, buf);
    fz::use_geometry(g);
  } catch (const std::exception&) {
  } catch (const boost::archive::archive_exception&) {
  }
  return 0;
}
