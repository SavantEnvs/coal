// BVHModel<BV> build (beginModel/addVertex/addTriangle/endModel: BV fitters, splitters) plus
// mesh-mesh and mesh-shape collide/distance traversals.
#include "fuzz_common.h"
#include "coal/BVH/BVH_model.h"
#include "coal/BVH/BVH_utility.h"
#include "coal/internal/BV_splitter.h"
using namespace coal;

template <typename BV>
static BVHModelBase* build(FuzzedDataProvider& p) {
  auto* m = new BVHModel<BV>();
  m->bv_splitter.reset(new BVSplitter<BV>(
      (SplitMethodType)p.ConsumeIntegralInRange<int>(0, 2)));
  unsigned nv = p.ConsumeIntegralInRange<unsigned>(3, 48);
  unsigned nt = p.ConsumeIntegralInRange<unsigned>(1, 48);
  m->beginModel(nt, nv);
  std::vector<Vec3s> vs;
  for (unsigned i = 0; i < nv; ++i) vs.push_back(fz::vec(p, -5, 5));
  for (unsigned i = 0; i < nt; ++i) {
    unsigned a = p.ConsumeIntegralInRange<unsigned>(0, nv - 1);
    unsigned b = p.ConsumeIntegralInRange<unsigned>(0, nv - 1);
    unsigned c = p.ConsumeIntegralInRange<unsigned>(0, nv - 1);
    m->addTriangle(vs[a], vs[b], vs[c]);
  }
  m->endModel();
  return m;
}
static BVHModelBase* any(FuzzedDataProvider& p) {
  switch (p.ConsumeIntegralInRange<int>(0, 7)) {
    case 0: return build<AABB>(p);
    case 1: return build<OBB>(p);
    case 2: return build<RSS>(p);
    case 3: return build<kIOS>(p);
    case 4: return build<KDOP<16>>(p);
    case 5: return build<KDOP<18>>(p);
    case 6: return build<KDOP<24>>(p);
    default: return build<OBBRSS>(p);
  }
}
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  FuzzedDataProvider p(data, size);
  try {
    std::unique_ptr<BVHModelBase> a(any(p));
    std::unique_ptr<CollisionGeometry> b;
    if (p.ConsumeBool()) b.reset(any(p)); else b.reset(fz::shape(p));
    Transform3s ta = fz::transform(p), tb = fz::transform(p, true);
    CollisionRequest req = fz::request(p);
    fz::query(a.get(), ta, b.get(), tb, req, false);
    a->computeLocalAABB();
    AABB box(fz::vec(p, -5, 0), fz::vec(p, 0, 5));
    if (auto* ob = dynamic_cast<BVHModel<OBBRSS>*>(a.get())) {
      std::unique_ptr<BVHModel<OBBRSS>> ex(BVHExtract(*ob, Transform3s(), box));
    }
  } catch (const std::exception&) {
  }
  return 0;
}
