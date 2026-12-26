#ifndef DEPOSIT_H
#define DEPOSIT_H

#include "bank.h"

typedef struct {
    char  account_id[ACCOUNT_ID_BUF];
    Kurus amount;
    Kurus fee;
    Kurus new_balance;
} DepositReceipt;

BankError execute_deposit(BankState *state,
                          const char *account_id,
                          const char *owner_input,
                          const char *amount_text,
                          DepositReceipt *out_receipt);

#endif
