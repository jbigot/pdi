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

#include <string_view>

#include <gtest/gtest.h>

#include <pdi/expression.h>

#include "mocks/context_mock.h"

using PDI::Expression;
using std::string_view;

struct ExpressionStringViewTest: public testing::Test {
	MockContext ctx;
};

TEST_F(ExpressionStringViewTest, string_view_is_parsed)
{
	EXPECT_EQ(Expression(string_view("2 + 3")).to_long(ctx), 5);
	EXPECT_EQ(Expression(string_view("a string")).to_string(ctx), "a string");
}

TEST_F(ExpressionStringViewTest, string_view_is_not_read_past_its_end)
{
	EXPECT_EQ(Expression(string_view("2 + 3xyz", 5)).to_long(ctx), 5);
	EXPECT_EQ(Expression(string_view("a string", 1)).to_string(ctx), "a");
}
