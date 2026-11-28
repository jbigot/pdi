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

#include <pdi/expression.h>

#include "mocks/context_mock.h"

using PDI::Expression;

struct ExpressionConversionTest: public testing::Test {
	MockContext ctx;
};

TEST_F(ExpressionConversionTest, operators_with_a_number)
{
	EXPECT_EQ((Expression("3") + 4L).to_long(ctx), 7);
	EXPECT_EQ((Expression("3") * 2.5).to_double(ctx), 7.5);
}

TEST_F(ExpressionConversionTest, operators_with_a_c_string)
{
	EXPECT_EQ((Expression("3") + "4").to_long(ctx), 7);
}

TEST_F(ExpressionConversionTest, conversion_to_bool)
{
	EXPECT_TRUE(Expression("3"));
	EXPECT_FALSE(Expression());
	EXPECT_TRUE(!Expression());
	if (Expression e{"3"}; !e) {
		FAIL();
	}
}
