// One-off generator for the committed seed corpora (not built by build.sh). Usage: gen_seeds <outdir>
// Writes text/binary/XML archives of representative geometries and a small .bt octomap.
#include <fstream>
#include "../harnesses/fuzz_serialization.h"
#include <boost/archive/xml_oarchive.hpp>
#include <octomap/OcTree.h>
using namespace coal;
static void put(const std::string& p, const std::string& s) { std::ofstream(p, std::ios::binary) << s; }
int main(int argc, char** argv) {
  std::string out = argv[1];
  std::vector<std::pair<std::string, std::shared_ptr<CollisionGeometry>>> gs;
  gs.push_back({"box", std::make_shared<Box>(1, 2, 3)});
  gs.push_back({"sphere", std::make_shared<Sphere>(0.5)});
  gs.push_back({"capsule", std::make_shared<Capsule>(0.5, 2)});
  gs.push_back({"halfspace", std::make_shared<Halfspace>(Vec3s(0, 0, 1), 0.1)});
  auto pts = std::make_shared<std::vector<Vec3s>>();
  for (int i = 0; i < 8; ++i) pts->push_back(Vec3s(i & 1, (i >> 1) & 1, (i >> 2) & 1));
  gs.push_back({"convex", std::shared_ptr<CollisionGeometry>(ConvexBase32::convexHull(pts, 8, true, "Qt"))});
  auto m = std::make_shared<BVHModel<OBBRSS>>();
  m->beginModel(); m->addTriangle(Vec3s(0,0,0), Vec3s(1,0,0), Vec3s(0,1,0));
  m->addTriangle(Vec3s(0,0,0), Vec3s(0,1,0), Vec3s(0,0,1)); m->endModel();
  gs.push_back({"bvh_obbrss", m});
  auto a = std::make_shared<BVHModel<AABB>>();
  a->beginModel(); a->addTriangle(Vec3s(0,0,0), Vec3s(1,0,0), Vec3s(0,1,0)); a->endModel();
  gs.push_back({"bvh_aabb", a});
  MatrixXs h(3, 3); h << 0, 1, 0, 1, 2, 1, 0, 1, 0;
  gs.push_back({"hfield_aabb", std::make_shared<HeightField<AABB>>(2, 2, h, -1)});
  gs.push_back({"hfield_obbrss", std::make_shared<HeightField<OBBRSS>>(2, 2, h, -1)});
  octomap::OcTree tree(0.1);
  for (int i = 0; i < 20; ++i) tree.updateNode(octomap::point3d(0.1f * i, 0.05f * i, 0.02f * i), true);
  tree.updateNode(octomap::point3d(-0.5f, 0.3f, 0.1f), false);
  tree.writeBinary(out + "/fuzz_octree/small.bt");
  gs.push_back({"octree", std::make_shared<OcTree>(std::make_shared<octomap::OcTree>(tree))});
  for (auto& g : gs) {
    put(out + "/fuzz_serialization_text/" + g.first + ".txt", serialization::saveToString(g.second));
    boost::asio::streambuf buf; serialization::saveToBuffer(g.second, buf);
    put(out + "/fuzz_serialization_binary/" + g.first + ".bin",
        std::string(std::istreambuf_iterator<char>(&buf), std::istreambuf_iterator<char>()));
    std::ostringstream os;
    { boost::archive::xml_oarchive oa(os, boost::archive::no_codecvt);
      oa << boost::serialization::make_nvp("value", g.second); }
    put(out + "/fuzz_serialization_xml/" + g.first + ".xml", std::string(1, '\0') + os.str());
  }
  CollisionRequest creq(CONTACT, 3); CollisionResult cres; DistanceRequest dreq(true); DistanceResult dres;
  Box b1(1, 1, 1), b2(1, 1, 1);
  collide(&b1, Transform3s(), &b2, Transform3s(Vec3s(0.5, 0, 0)), creq, cres);
  distance(&b1, Transform3s(), &b2, Transform3s(Vec3s(3, 0, 0)), dreq, dres);
  auto xml = [](auto& v) { std::ostringstream os;
    { boost::archive::xml_oarchive oa(os, boost::archive::no_codecvt); oa << boost::serialization::make_nvp("value", v); }
    return os.str(); };
  put(out + "/fuzz_serialization_xml/collision_request.xml", std::string(1, '\1') + xml(creq));
  put(out + "/fuzz_serialization_xml/collision_result.xml", std::string(1, '\2') + xml(cres));
  put(out + "/fuzz_serialization_xml/distance_request.xml", std::string(1, '\3') + xml(dreq));
  put(out + "/fuzz_serialization_xml/distance_result.xml", std::string(1, '\4') + xml(dres));
  return 0;
}
