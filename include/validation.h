#ifndef VALIDATION_H
#define VALIDATION_H

#include "bank.h"

bool is_valid_account_id(const char *text);
bool is_valid_owner_name(const char *text);
bool parse_amount(const char *text, bool allow_zero, Kurus *out_kurus, bool *out_overflow);
bool parse_company_code(const char *text, CompanyCode *out_company);

#endif
