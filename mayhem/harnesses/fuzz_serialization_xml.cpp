// Boost XML archive (the loadFromXML front-end over a stream) of a geometry or of the query
// data types (CollisionRequest/Result, DistanceRequest/Result, ContactPatchResult). The first
// byte picks the top-level type.
#include "fuzz_serialization.h"
#include <boost/archive/xml_iarchive.hpp>
#include <boost/serialization/nvp.hpp>
template <typename T>
static void load(std::istream& is) {
  T obj;
  boost::archive::xml_iarchive ia(is, boost::archive::no_codecvt);
  ia >> boost::serialization::make_nvp("value", obj);
}
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  std::istringstream is(std::string(reinterpret_cast<const char*>(data) + 1, size - 1));
  try {
    switch (data[0] % 6) {
      case 0: {
        std::shared_ptr<coal::CollisionGeometry> g;
        boost::archive::xml_iarchive ia(is, boost::archive::no_codecvt);
        ia >> boost::serialization::make_nvp("value", g);
        fz::use_geometry(g);
        break;
      }
      case 1: load<coal::CollisionRequest>(is); break;
      case 2: load<coal::CollisionResult>(is); break;
      case 3: load<coal::DistanceRequest>(is); break;
      case 4: load<coal::DistanceResult>(is); break;
      default: load<coal::ContactPatchResult>(is); break;
    }
  } catch (const std::exception&) {
  } catch (const boost::archive::archive_exception&) {
  }
  return 0;
}
