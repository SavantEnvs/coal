// Broadphase managers: registerObjects/setup/update/unregister/collide/distance, including the
// DynamicAABBTree topdown_1 / init_0..3 builders (mined fix: HierarchyTree::topdown_1 iterator).
#include "fuzz_common.h"
#include "coal/broadphase/broadphase.h"
#include "coal/broadphase/default_broadphase_callbacks.h"
using namespace coal;
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  FuzzedDataProvider p(data, size);
  std::unique_ptr<BroadPhaseCollisionManager> mgr;
  int kind = p.ConsumeIntegralInRange<int>(0, 6);
  int level = p.ConsumeIntegralInRange<int>(0, 1), thr = p.ConsumeIntegralInRange<int>(1, 16);
  int init = p.ConsumeIntegralInRange<int>(0, 3);
  switch (kind) {
    case 0: { auto* m = new DynamicAABBTreeCollisionManager();
              *m->tree_topdown_level = level; *m->tree_topdown_balance_threshold = thr;
              m->tree_init_level = init; mgr.reset(m); break; }
    case 1: { auto* m = new DynamicAABBTreeArrayCollisionManager();
              *m->tree_topdown_level = level; *m->tree_topdown_balance_threshold = thr;
              m->tree_init_level = init; mgr.reset(m); break; }
    case 2: mgr.reset(new SaPCollisionManager()); break;
    case 3: mgr.reset(new SSaPCollisionManager()); break;
    case 4: mgr.reset(new IntervalTreeCollisionManager()); break;
    case 5: mgr.reset(new NaiveCollisionManager()); break;
    default: {
      typedef SpatialHashingCollisionManager<detail::SparseHashTable<
          AABB, CollisionObject*, detail::SpatialHash>> SH;
      mgr.reset(new SH(fz::scalar(p, 0.5, 5), Vec3s(-20, -20, -20), Vec3s(20, 20, 20)));
    }
  }
  std::vector<std::unique_ptr<CollisionObject>> objs;
  std::vector<CollisionObject*> raw;
  unsigned n = p.ConsumeIntegralInRange<unsigned>(0, 48);
  for (unsigned i = 0; i < n; ++i) {
    std::shared_ptr<CollisionGeometry> g(p.ConsumeBool() ? (CollisionGeometry*)new Box(
        fz::scalar(p, 0.01, 3), fz::scalar(p, 0.01, 3), fz::scalar(p, 0.01, 3))
                                         : new Sphere(fz::scalar(p, 0.01, 3)));
    objs.emplace_back(new CollisionObject(g, fz::transform(p)));
    raw.push_back(objs.back().get());
  }
  try {
    mgr->registerObjects(raw);
    mgr->setup();
    std::vector<bool> live(raw.size(), true);
    while (p.remaining_bytes() > 0) {
      int op = p.ConsumeIntegralInRange<int>(0, 5);
      size_t idx = raw.empty() ? 0 : p.ConsumeIntegralInRange<size_t>(0, raw.size() - 1);
      if (op == 0 && !raw.empty()) {
        raw[idx]->setTransform(fz::transform(p)); raw[idx]->computeAABB();
        if (live[idx]) mgr->update(raw[idx]); else mgr->update();
      } else if (op == 1 && !raw.empty()) {
        if (live[idx]) mgr->unregisterObject(raw[idx]); else mgr->registerObject(raw[idx]);
        live[idx] = !live[idx];
      } else if (op == 2) {
        CollisionCallBackDefault cb; cb.data.request.num_max_contacts = 4;
        mgr->collide(&cb);
      } else if (op == 3) {
        DistanceCallBackDefault cb; mgr->distance(&cb);
      } else if (op == 4 && !raw.empty()) {
        CollisionCallBackDefault cb; mgr->collide(raw[idx], &cb);
        DistanceCallBackDefault db; mgr->distance(raw[idx], &db);
      } else {
        mgr->setup();
      }
    }
  } catch (const std::exception&) {
  }
  mgr->clear();
  return 0;
}
