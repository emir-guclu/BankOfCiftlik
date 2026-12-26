#include "account.h"

#include <string.h>

Account *find_account(BankState *state, const char *id)
{
    for (size_t i = 0; i < state->account_count; i++) {
        if (strcmp(state->accounts[i].id, id) == 0) {
            return &state->accounts[i];
        }
    }
    return NULL;
}
