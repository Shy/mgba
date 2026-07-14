#include "util/test/suite.h"

#include <mgba-util/als.h>

M_TEST_DEFINE(alsInit) {
	bool hasSensor = mALSHasSensor();
	int level = mALSReadLevel();
	if (hasSensor) {
		assert_true(level >= 0 && level <= 15);
	} else {
		assert_int_equal(level, -1);
	}
}

M_TEST_SUITE_DEFINE(ALS,
	cmocka_unit_test(alsInit)
)
