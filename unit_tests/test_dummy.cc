/*******************************************************************************************************************************
 * @file   test_dummy.cc
 *
 * @brief  Dummy test file
 *
 * @date   2025-05-01
 * @author Aryan Kashem
 *******************************************************************************************************************************/

/* Standard library Headers */

/* Inter-component Headers */
#include <gtest/gtest.h>

/* Intra-component Headers */

TEST(DummyTest, AlwaysPass) {
    EXPECT_EQ(1U, 1U);
}