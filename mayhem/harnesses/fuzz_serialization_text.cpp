// coal::serialization::loadFromString (Boost text archive) of shared_ptr<CollisionGeometry>.
#include "fuzz_serialization.h"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string s(reinterpret_cast<const char*>(data), size);
  try {
    std::shared_ptr<coal::CollisionGeometry> g;
    coal::serialization::loadFromString(g, s);
    fz::use_geometry(g);
  } catch (const std::exception&) {
  } catch (const boost::archive::archive_exception&) {
  }
  return 0;
}
