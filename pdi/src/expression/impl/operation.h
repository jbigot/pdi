/*******************************************************************************
 * Copyright (C) 2015-2021 Commissariat a l'energie atomique et aux energies alternatives (CEA)
 * Copyright (C) 2020 Institute of Bioorganic Chemistry Polish Academy of Science (PSNC)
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

#ifndef PDI_EXPRESSION_IMPL_OPERATION_H_
#define PDI_EXPRESSION_IMPL_OPERATION_H_

#include <memory>
#include <optional>
#include <string>

#include "pdi/context.h"
#include "pdi/datatype.h"
#include "../impl.h"

namespace PDI {

/** An expression implemented by a an operation
 */
struct PDI_NO_EXPORT Expression::Impl::Operation: Expression::Impl {
	/** The binary operators that can be used in expressions
	  */
	enum Operator {
		PLUS = '+',
		MINUS = '-',
		MULT = '*',
		DIV = '/',
		MOD = '%',
		EQUAL = '=',
		AND = '&',
		OR = '|',
		GT = '>',
		LT = '<',
		GET = ']',
		LET = '['
	};

	using Operand = std::pair<Operator, Expression>;

	Expression m_first_operand;

	std::vector<Operand> m_operands;

	/** The string literal of the text this operation was parsed from, when it was parsed as a whole $-expression
	 *
	 * The operation evaluates to it when one of its operands evaluates to a string.
	 * It is empty for an operation nested in another one, or built with the C++ operators, which then fails to evaluate on a string operand.
	 */
	Expression m_as_string;

	/** Evaluates the operation
	 *
	 * \param ctx the context in which to evaluate the operands
	 * \return the value of the operation, or nothing when one of its operands, or of the operations nested in it, evaluates to a string
	 */
	std::optional<Ref> evaluate(Context& ctx) const;

	/** Evaluates an operand of the operation
	 *
	 * \param ctx the context in which to evaluate the operand
	 * \param operand the operand to evaluate
	 * \return the value of the operand, or nothing when it, or an operand of the operation it is, evaluates to a string
	 */
	static std::optional<Ref> evaluate_operand(Context& ctx, const Expression& operand);

	/** Accesses the string this operation evaluates to when one of its operands is a string, throws if there is none
	 *
	 * \return the string literal of the text this operation was parsed from
	 */
	const Expression& as_string() const;

	template <class O1>
	static Ref evalp(O1, Operator, Ref_r);

	template <class O1, class O2>
	static Ref eval(O1, Operator, O2);

	Operation();

	Operation(Expression first_operand, Operator op, Expression secend_operand);

	std::unique_ptr<Impl> clone() const override;

	double to_double(Context& ctx) const override;

	long to_long(Context& ctx) const override;

	std::string to_string(Context& ctx) const override;

	Ref to_ref(Context& ctx) const override;

	size_t copy_value(Context& ctx, void* buffer, Datatype_sptr type) const override;

	static std::unique_ptr<Impl> parse(char const ** val_str, int level);

	static int op_level(const char* op);

	static Operator parse_operator(char const ** val_str, int level);
};

} // namespace PDI

#endif //PDI_EXPRESSION_IMPL_OPERATION_H_
