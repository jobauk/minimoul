#include "symbols.h"
#include "test_macro.h"
#include "test_runner.h"

void test_fn(TestContext* ctx) {
  describe("ex01", {
    test("compiles successfully", {
      assert_eq("%d", 0, 0);
      ;
    });
  });
}
