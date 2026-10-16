/*******************************************************************************
 * Copyright (C) 2015-2025 Commissariat a l'energie atomique et aux energies alternatives (CEA)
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

#include "config.h"

#include <iomanip>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

#include "pdi/array_datatype.h"
#include "pdi/context.h"
#include "pdi/datatype.h"
#include "pdi/error.h"
#include "pdi/pointer_datatype.h"
#include "pdi/record_datatype.h"
#include "pdi/ref_any.h"
#include "pdi/scalar_datatype.h"

#include "impl.h"
#include "impl/float_literal.h"
#include "impl/int_literal.h"
#include "impl/mapping.h"
#include "impl/operation.h"
#include "impl/reference_expression.h"
#include "impl/sequence.h"
#include "impl/string_literal.h"

namespace PDI {

using std::dynamic_pointer_cast;
using std::nullopt;
using std::optional;
using std::setprecision;
using std::string;
using std::string_view;
using std::stringstream;
using std::unique_ptr;

Expression::Impl::~Impl() = default;

string Expression::Impl::to_string(Context& ctx) const
{
	Ref_r raw_data = to_ref(ctx);
	if (optional<string_view> const content = char_array_content(raw_data)) {
		return string{*content};
	}
	long lres = to_long(ctx);
	double dres = to_double(ctx);
	stringstream result;
	if (static_cast<double>(lres) == dres) {
		result << lres;
	} else {
		result << setprecision(17) << dres;
	}
	return result.str();
}

optional<string_view> Expression::Impl::char_array_content(const Ref_r& ref)
{
	if (auto&& array_type = dynamic_pointer_cast<const Array_datatype>(ref.type())) {
		if (auto&& scal_type = dynamic_pointer_cast<const Scalar_datatype>(array_type->subtype())) {
			if (scal_type->datasize() == 1 && (scal_type->kind() == Scalar_kind::SIGNED || scal_type->kind() == Scalar_kind::UNSIGNED)) {
				string_view const content{static_cast<const char*>(ref.get()), array_type->size()};
				return content.substr(0, content.find('\0'));
			}
		}
	}
	return nullopt;
}

Ref Expression::Impl::to_ref(Context& ctx, Datatype_sptr type) const
{
	auto al = static_cast<std::align_val_t>(type->alignment());
	auto data = operator new (type->buffersize(), al);
	Ref_rw result{data, [al](void* v) { operator delete (v, al); }, type, true, true};
	copy_value(ctx, result.get(), type);
	return result;
}

unique_ptr<Expression::Impl> Expression::Impl::parse(PC_tree_t value)
{
	if (PDI::is_map(value)) {
		return unique_ptr<Impl>{new Mapping{value}};
	} else if (PDI::is_list(value)) {
		return unique_ptr<Impl>{new Sequence{value}};
	} else {
		return parse(PDI::to_string(value).c_str());
	}
}

unique_ptr<Expression::Impl> Expression::Impl::parse(char const * val_str)
{
	try { // parse as a space enclosed intval
		const char* parse_val = val_str;
		while (isspace(*parse_val))
			++parse_val;
		unique_ptr<Expression::Impl> result = Impl::Operation::parse(&parse_val, 1);
		while (isspace(*parse_val))
			++parse_val;
		if (!*parse_val) return result; // take this if we parsed the whole string, otherwise, parse as a string
	} catch (Error&) {
	}
	// in case of error, parse as a string
	return Impl::String_literal::parse(&val_str);
}

unique_ptr<Expression::Impl> Expression::Impl::parse_term(char const ** val_str)
{
	if (**val_str == '(') {
		const char* term = *val_str;
		++term;
		while (isspace(*term))
			++term;
		unique_ptr<Expression::Impl> result = Operation::parse(&term, 1);
		if (*term != ')') throw Value_error{"Expected ')', found '{}'", *term};
		++term;
		while (isspace(*term))
			++term;
		*val_str = term;
		return result;
	} else if (**val_str == '$') {
		return Reference_expression::parse(val_str);
	} else if (string(*val_str).find(".") != string::npos) {
		return Float_literal::parse(val_str);
	} else {
		return Int_literal::parse(val_str);
	}
}

string Expression::Impl::parse_id(char const ** val_str)
{
	const char* id = *val_str;

	if (!((*id >= 'a' && *id <= 'z') || (*id >= 'A' && *id <= 'Z') || (*id == '_'))) {
		throw Value_error{"Invalid first ID character: {}", *id};
	}
	++id;
	size_t id_len = 1;

	while ((*id >= 'a' && *id <= 'z') || (*id >= 'A' && *id <= 'Z') || (*id >= '0' && *id <= '9') || (*id == '_')) {
		++(id_len);
		++id;
	}

	string result{*val_str, id_len};
	*val_str = id;
	return result;
}

} // namespace PDI
