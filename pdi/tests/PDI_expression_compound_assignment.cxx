/*******************************************************************************
 * Copyright (C) 2026 Julien Bigot <julien@julien-bigot.fr>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * * Redistributions of source code must retain the above copyright
 *   notice, this list of conditions and the following disclaimer.
 * * Redistributions in binary form must reproduce the above copyright
 *   notice, this list of conditions and the following disclaimer in the
 *   documentation and/or other materials provided with the distribution.
 * * Neither the name of CEA nor the names of its contributors may be used to
 *   endorse or promote products derived from this software without specific
 *   prior written permission.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 ******************************************************************************/

#include <gtest/gtest.h>

#include <pdi/error.h>
#include <pdi/expression.h>

#include "mocks/context_mock.h"

using PDI::Error;
using PDI::Expression;

struct ExpressionAssignOperatorTest: public testing::Test {
	MockContext ctx;
};

TEST_F(ExpressionAssignOperatorTest, plus_assign)
{
	Expression a{"7"};
	a += Expression("3");
	EXPECT_EQ(a.to_long(ctx), (Expression("7") + Expression("3")).to_long(ctx));
	EXPECT_EQ(a.to_long(ctx), 10);
}

TEST_F(ExpressionAssignOperatorTest, minus_assign)
{
	Expression a{"7"};
	a -= Expression("3");
	EXPECT_EQ(a.to_long(ctx), (Expression("7") - Expression("3")).to_long(ctx));
	EXPECT_EQ(a.to_long(ctx), 4);
}

TEST_F(ExpressionAssignOperatorTest, mult_assign)
{
	Expression a{"7"};
	a *= Expression("3");
	EXPECT_EQ(a.to_long(ctx), (Expression("7") * Expression("3")).to_long(ctx));
	EXPECT_EQ(a.to_long(ctx), 21);
}

TEST_F(ExpressionAssignOperatorTest, div_assign)
{
	Expression a{"7"};
	a /= Expression("2");
	EXPECT_EQ(a.to_long(ctx), (Expression("7") / Expression("2")).to_long(ctx));
	EXPECT_EQ(a.to_long(ctx), 3);
}

TEST_F(ExpressionAssignOperatorTest, mod_assign)
{
	Expression a{"7"};
	a %= Expression("4");
	EXPECT_EQ(a.to_long(ctx), (Expression("7") % Expression("4")).to_long(ctx));
	EXPECT_EQ(a.to_long(ctx), 3);
}

TEST_F(ExpressionAssignOperatorTest, assign_returns_the_expression)
{
	Expression a{"1"};
	Expression& result = (a += Expression("1"));
	EXPECT_EQ(&result, &a);
	EXPECT_EQ((a += Expression("1") *= Expression("2")).to_long(ctx), 4);
}

TEST_F(ExpressionAssignOperatorTest, chained_assign)
{
	Expression a{"1"};
	a += Expression("2");
	a *= Expression("3");
	a -= Expression("4");
	EXPECT_EQ(a.to_long(ctx), 5);
}

TEST_F(ExpressionAssignOperatorTest, self_assign)
{
	Expression a{"3"};
	a += a;
	EXPECT_EQ(a.to_long(ctx), 6);
	a *= a;
	EXPECT_EQ(a.to_long(ctx), 36);
}

TEST_F(ExpressionAssignOperatorTest, operators_with_a_conversion)
{
	EXPECT_EQ((Expression("3") + 4L).to_long(ctx), 7);
	EXPECT_EQ((Expression("3") * 2.5).to_double(ctx), 7.5);
}

TEST_F(ExpressionAssignOperatorTest, assign_with_a_conversion)
{
	Expression a{"3"};
	a += 4L;
	a *= 2.;
	a -= "1";
	EXPECT_EQ(a.to_long(ctx), 13);
}

TEST_F(ExpressionAssignOperatorTest, assign_on_an_empty_expression_is_an_error)
{
	Expression empty;
	EXPECT_THROW(empty += Expression("1"), Error);
	EXPECT_THROW(empty -= Expression("1"), Error);
	EXPECT_THROW(empty *= Expression("1"), Error);
	EXPECT_THROW(empty /= Expression("1"), Error);
	EXPECT_THROW(empty %= Expression("1"), Error);
	EXPECT_FALSE(empty);
}

TEST_F(ExpressionAssignOperatorTest, assign_of_an_empty_expression_is_an_error)
{
	Expression a{"1"};
	EXPECT_THROW(a += Expression(), Error);
	EXPECT_EQ(a.to_long(ctx), 1);
}
