#include "validation.h"

#include <string.h>

bool is_valid_account_id(const char *text)
{
    size_t len;

    if (text == NULL) {
        return false;
    }
    len = strlen(text);
    if (len != ACCOUNT_ID_LEN) {
        return false;
    }
    for (int i = 0; i < ACCOUNT_ID_LEN; i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }
    return strcmp(text, "00000") != 0;
}

static int utf8_char_length(const unsigned char *s)
{
    uint32_t code;
    uint32_t minimum;
    int length;

    if (s[0] < 0x80) {
        return 1;
    }
    if ((s[0] & 0xE0) == 0xC0) {
        length = 2;
        code = s[0] & 0x1Fu;
        minimum = 0x80;
    } else if ((s[0] & 0xF0) == 0xE0) {
        length = 3;
        code = s[0] & 0x0Fu;
        minimum = 0x800;
    } else if ((s[0] & 0xF8) == 0xF0) {
        length = 4;
        code = s[0] & 0x07u;
        minimum = 0x10000;
    } else {
        return 0;
    }
    for (int i = 1; i < length; i++) {
        if ((s[i] & 0xC0) != 0x80) {
            return 0;
        }
        code = (code << 6) | (s[i] & 0x3Fu);
    }
    if (code < minimum || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) {
        return 0;
    }
    return length;
}

bool is_valid_owner_name(const char *text)
{
    const unsigned char *s;
    int characters = 0;
    bool has_visible = false;

    if (text == NULL) {
        return false;
    }
    s = (const unsigned char *)text;
    while (*s != '\0') {
        int length = utf8_char_length(s);

        if (length == 0) {
            return false;
        }
        if (*s == ',' || *s == '"' || *s == '\r' || *s == '\n') {
            return false;
        }
        if (*s != ' ' && *s != '\t') {
            has_visible = true;
        }
        characters++;
        if (characters > OWNER_NAME_MAX_LEN) {
            return false;
        }
        s += length;
    }
    return characters >= OWNER_NAME_MIN_LEN && has_visible;
}

bool parse_amount(const char *text, bool allow_zero, Kurus *out_kurus, bool *out_overflow)
{
    const char *p;
    Kurus lira = 0;
    Kurus kurus = 0;
    Kurus total = 0;
    int frac_digits = 0;
    bool overflow = false;

    if (out_overflow != NULL) {
        *out_overflow = false;
    }
    if (text == NULL || text[0] < '0' || text[0] > '9') {
        return false;
    }

    p = text;
    while (*p >= '0' && *p <= '9') {
        int digit = *p - '0';
        if (!overflow) {
            if (lira > (INT64_MAX - digit) / 10) {
                overflow = true;
            } else {
                lira = lira * 10 + digit;
            }
        }
        p++;
    }

    if (*p == '.') {
        p++;
        while (*p >= '0' && *p <= '9') {
            frac_digits++;
            if (frac_digits > 2) {
                return false;
            }
            kurus = kurus * 10 + (*p - '0');
            p++;
        }
        if (frac_digits == 0) {
            return false;
        }
        if (frac_digits == 1) {
            kurus *= 10;
        }
    }

    if (*p != '\0') {
        return false;
    }

    if (!overflow) {
        if (lira > (INT64_MAX - kurus) / 100) {
            overflow = true;
        } else {
            total = lira * 100 + kurus;
        }
    }

    if (!allow_zero && !overflow && total == 0) {
        return false;
    }

    if (out_overflow != NULL) {
        *out_overflow = overflow;
    }
    if (!overflow && out_kurus != NULL) {
        *out_kurus = total;
    }
    return true;
}

bool parse_company_code(const char *text, CompanyCode *out_company)
{
    CompanyCode code;

    if (text == NULL) {
        return false;
    }
    if (strcmp(text, "EC") == 0) {
        code = COMPANY_EC;
    } else if (strcmp(text, "CQ") == 0) {
        code = COMPANY_CQ;
    } else if (strcmp(text, "FI") == 0) {
        code = COMPANY_FI;
    } else {
        return false;
    }
    if (out_company != NULL) {
        *out_company = code;
    }
    return true;
}
