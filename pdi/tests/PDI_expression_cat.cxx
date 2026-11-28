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

#include <memory>
#include <string>

#include <gtest/gtest.h>

#include <pdi/array_datatype.h>
#include <pdi/error.h>
#include <pdi/expression.h>
#include <pdi/ref_any.h>
#include <pdi/scalar_datatype.h>

#include "mocks/context_mock.h"
#include "mocks/data_descriptor_mock.h"

using PDI::Array_datatype;
using PDI::cat;
using PDI::Error;
using PDI::Expression;
using PDI::Ref;
using PDI::Ref_r;
using PDI::Scalar_datatype;
using PDI::Scalar_kind;
using std::string;

namespace {

/** Makes a data descriptor of a context return a char array holding exactly the characters of a string, without any terminating null
 */
void expose_string(MockContext& ctx, MockDataDescriptor& desc, const char* name, string& content)
{
	EXPECT_CALL(ctx, desc(testing::Matcher<const char*>(testing::StrEq(name)))).WillRepeatedly(testing::ReturnRef(desc));
	EXPECT_CALL(desc, ref()).WillRepeatedly([&content] {
		return Ref(
			content.data(),
			[](void*) {},
			Array_datatype::make(Scalar_datatype::make(Scalar_kind::UNSIGNED, sizeof(char)), content.size()),
			true,
			true
		);
	});
}

/** Makes a data descriptor of a context return a long
 */
void expose_long(MockContext& ctx, MockDataDescriptor& desc, const char* name, long& content)
{
	EXPECT_CALL(ctx, desc(testing::Matcher<const char*>(testing::StrEq(name)))).WillRepeatedly(testing::ReturnRef(desc));
	EXPECT_CALL(desc, ref()).WillRepeatedly([&content] {
		return Ref(&content, [](void*) {}, Scalar_datatype::make(Scalar_kind::SIGNED, sizeof(long)), true, true);
	});
}

/** A char array datatype
 */
PDI::Datatype_sptr char_array(size_t size)
{
	return Array_datatype::make(Scalar_datatype::make(Scalar_kind::UNSIGNED, sizeof(char)), size);
}

} // namespace

/** A context exposing the strings "hello" as `first` and "world" as `second`, without any terminating null, and 3 as `n`
 */
struct ExpressionStringTest: public testing::Test {
	MockContext ctx;
	string first = "hello";
	string second = "world";
	long n = 3;
	MockDataDescriptor first_desc;
	MockDataDescriptor second_desc;
	MockDataDescriptor n_desc;

	void SetUp() override
	{
		expose_string(ctx, first_desc, "first", first);
		expose_string(ctx, second_desc, "second", second);
		expose_long(ctx, n_desc, "n", n);
	}
};

TEST_F(ExpressionStringTest, cat_of_strings)
{
	EXPECT_EQ(cat(Expression("foo"), Expression("bar")).to_string(ctx), "foobar");
	EXPECT_EQ(cat(cat(Expression("a"), Expression("b")), Expression("c")).to_string(ctx), "abc");
}

TEST_F(ExpressionStringTest, cat_to_ref)
{
	Ref_r ref{cat(Expression("foo"), Expression("bar")).to_ref(ctx)};
	auto array_type = std::dynamic_pointer_cast<const Array_datatype>(ref.type());
	ASSERT_TRUE(array_type);
	EXPECT_EQ(array_type->size(), 7);
	EXPECT_STREQ(static_cast<const char*>(ref.get()), "foobar");
}

TEST_F(ExpressionStringTest, cat_copied_to_a_char_array)
{
	Ref_r ref{cat(Expression("${first}"), Expression("${second}")).to_ref(ctx, char_array(16))};
	EXPECT_STREQ(static_cast<const char*>(ref.get()), "helloworld");
}

TEST_F(ExpressionStringTest, cat_does_not_parse_its_operands_again)
{
	EXPECT_EQ(cat(Expression("\\$a"), Expression("\\${b}")).to_string(ctx), "$a${b}");
	EXPECT_EQ(cat(Expression("\\$"), Expression("first")).to_string(ctx), "$first");
}

TEST_F(ExpressionStringTest, cat_of_references)
{
	EXPECT_EQ(cat(Expression("${first}"), Expression("${second}")).to_string(ctx), "helloworld");
	EXPECT_EQ(cat(Expression("${first}"), Expression("foo")).to_string(ctx), "hellofoo");
	EXPECT_EQ(cat(Expression("foo"), Expression("${first}")).to_string(ctx), "foohello");
}

TEST_F(ExpressionStringTest, cat_of_strings_with_references)
{
	EXPECT_EQ(cat(Expression("<${first}"), Expression("${second}>")).to_string(ctx), "<helloworld>");
	EXPECT_EQ(cat(Expression("${first}_"), Expression("_${second}")).to_string(ctx), "hello__world");
	EXPECT_EQ(cat(Expression("${first}${first}"), Expression("${second}${second}")).to_string(ctx), "hellohelloworldworld");
	EXPECT_EQ(cat(Expression("${first}${first}"), Expression("x")).to_string(ctx), "hellohellox");
}

TEST_F(ExpressionStringTest, cat_of_numbers)
{
	EXPECT_EQ(cat(Expression(1L), Expression("x")).to_string(ctx), "1x");
	EXPECT_EQ(cat(Expression("x"), Expression(1.5)).to_string(ctx), "x1.5");
	EXPECT_EQ(cat(Expression("1 + 2"), Expression("x")).to_string(ctx), "3x");
	EXPECT_EQ(cat(Expression("${n}"), Expression("x")).to_string(ctx), "3x");
}

TEST_F(ExpressionStringTest, cat_behaves_as_a_string_with_both_references)
{
	EXPECT_EQ(cat(Expression("${first}"), Expression("${n}")).to_string(ctx), Expression("${first}${n}").to_string(ctx));
	EXPECT_EQ(cat(Expression("${n}"), Expression("${n}")).to_string(ctx), Expression("${n}${n}").to_string(ctx));
}

TEST_F(ExpressionStringTest, cat_of_an_empty_expression)
{
	EXPECT_EQ(cat(Expression(), Expression("x")).to_string(ctx), "x");
	EXPECT_EQ(cat(Expression("x"), Expression()).to_string(ctx), "x");
	EXPECT_TRUE(cat(Expression(), Expression()));
	EXPECT_EQ(cat(Expression(), Expression()).to_string(ctx), "");
}

TEST_F(ExpressionStringTest, cat_is_evaluated_late)
{
	Expression result = cat(Expression("${first}."), Expression(".${second}"));
	EXPECT_EQ(result.to_string(ctx), "hello..world");
	second[0] = 'W';
	EXPECT_EQ(result.to_string(ctx), "hello..World");
}

TEST_F(ExpressionStringTest, cat_operands_are_left_untouched)
{
	Expression a{"foo"};
	Expression b{"bar"};
	Expression result = cat(a, b);
	EXPECT_EQ(a.to_string(ctx), "foo");
	EXPECT_EQ(b.to_string(ctx), "bar");
	EXPECT_EQ(result.to_string(ctx), "foobar");
}

TEST_F(ExpressionStringTest, cat_in_place)
{
	Expression result{"foo"};
	Expression& returned = result.cat(Expression("bar"));
	EXPECT_EQ(&returned, &result);
	EXPECT_EQ(result.to_string(ctx), "foobar");
	result.cat(Expression("${first}")).cat(Expression("!"));
	EXPECT_EQ(result.to_string(ctx), "foobarhello!");
}

TEST_F(ExpressionStringTest, cat_in_place_of_an_empty_expression)
{
	Expression result;
	result.cat(Expression("${first}"));
	EXPECT_EQ(result.to_string(ctx), "hello");
}

TEST_F(ExpressionStringTest, cat_with_itself)
{
	Expression a{"ab"};
	a.cat(a);
	EXPECT_EQ(a.to_string(ctx), "abab");
	Expression ref{"${first}"};
	ref.cat(ref);
	EXPECT_EQ(ref.to_string(ctx), "hellohello");
}

TEST_F(ExpressionStringTest, operation_on_numbers)
{
	EXPECT_EQ(Expression("${n}+1").to_long(ctx), 4);
	EXPECT_EQ(Expression("${n}+1").to_string(ctx), "4");
	EXPECT_EQ(Expression("(${n}+1)*2").to_long(ctx), 8);
}

TEST_F(ExpressionStringTest, operation_on_strings_is_its_text)
{
	EXPECT_EQ(Expression("${first}+${second}").to_string(ctx), "hello+world");
	EXPECT_EQ(Expression("${first}+ ${second}").to_string(ctx), "hello+ world");
	EXPECT_EQ(Expression("${first}-${second}").to_string(ctx), "hello-world");
	EXPECT_EQ(Expression("${first}*${second}+${first}").to_string(ctx), "hello*world+hello");
	EXPECT_EQ(Expression("(${first}+${second})*2").to_string(ctx), "(hello+world)*2");
}

TEST_F(ExpressionStringTest, operation_on_a_string_and_a_number_is_its_text)
{
	EXPECT_EQ(Expression("${first}+1").to_string(ctx), "hello+1");
	EXPECT_EQ(Expression("1+${first}").to_string(ctx), "1+hello");
	EXPECT_EQ(Expression("${n}+${first}").to_string(ctx), "3+hello");
	EXPECT_EQ(Expression("${n}*2+${first}").to_string(ctx), "3*2+hello");
}

TEST_F(ExpressionStringTest, operation_on_strings_is_evaluated_late)
{
	Expression result{"${first}+${n}"};
	EXPECT_EQ(result.to_string(ctx), "hello+3");
	n = 4;
	EXPECT_EQ(result.to_string(ctx), "hello+4");
	first[0] = 'j';
	EXPECT_EQ(result.to_string(ctx), "jello+4");
}

TEST_F(ExpressionStringTest, operation_on_strings_to_ref)
{
	Ref_r ref{Expression("${first}+${second}").to_ref(ctx)};
	auto array_type = std::dynamic_pointer_cast<const Array_datatype>(ref.type());
	ASSERT_TRUE(array_type);
	EXPECT_EQ(array_type->size(), 12);
	EXPECT_STREQ(static_cast<const char*>(ref.get()), "hello+world");
}

TEST_F(ExpressionStringTest, operation_on_strings_copied_to_a_char_array)
{
	Ref_r ref{Expression("${first}+${second}").to_ref(ctx, char_array(16))};
	EXPECT_STREQ(static_cast<const char*>(ref.get()), "hello+world");
}

TEST_F(ExpressionStringTest, operation_on_strings_is_not_a_number)
{
	EXPECT_THROW(Expression("${first}+${second}").to_long(ctx), Error);
	EXPECT_THROW(Expression("${first}+${second}").to_double(ctx), Error);
}

TEST_F(ExpressionStringTest, cat_of_an_operation_on_strings)
{
	EXPECT_EQ(cat(Expression("${first}+${second}"), Expression("!")).to_string(ctx), "hello+world!");
}

TEST_F(ExpressionStringTest, operation_on_strings_in_a_string_is_an_error)
{
	EXPECT_THROW(Expression("<$(${first}+${second})>").to_string(ctx), Error);
	EXPECT_THROW(Expression("<$(${first}+1)>").to_string(ctx), Error);
}

TEST_F(ExpressionStringTest, cpp_operators_on_strings_are_an_error)
{
	EXPECT_THROW((Expression("foo") + Expression("bar")).to_string(ctx), Error);
	EXPECT_THROW((Expression("${first}") + Expression("${second}")).to_string(ctx), Error);
	EXPECT_THROW((Expression("${first}") + Expression("1")).to_string(ctx), Error);
	EXPECT_THROW((Expression("1") + Expression("foo")).to_string(ctx), Error);
	EXPECT_THROW((Expression("foo") - Expression("bar")).to_string(ctx), Error);
	EXPECT_THROW((Expression("foo") * Expression("bar")).to_string(ctx), Error);
	EXPECT_THROW((Expression("foo") / Expression("bar")).to_string(ctx), Error);
	EXPECT_THROW((Expression("foo") % Expression("bar")).to_string(ctx), Error);
}

TEST_F(ExpressionStringTest, cpp_operator_on_an_operation_on_strings_is_an_error)
{
	EXPECT_THROW((Expression("${first}+${second}") + Expression("1")).to_string(ctx), Error);
}
