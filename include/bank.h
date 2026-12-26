#ifndef BANK_H
#define BANK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef int64_t Kurus;

#define ACCOUNT_ID_LEN       5
#define ACCOUNT_ID_BUF       (ACCOUNT_ID_LEN + 1)
#define ACCOUNT_ID_MIN       1
#define ACCOUNT_ID_MAX       99999

#define OWNER_NAME_MIN_LEN   1
#define OWNER_NAME_MAX_LEN   20
#define OWNER_NAME_BUF       (OWNER_NAME_MAX_LEN * 4 + 1)

#define COMPANY_CODE_LEN     2
#define COMPANY_CODE_BUF     (COMPANY_CODE_LEN + 1)

#define COMMAND_BUF          32
#define BANK_PATH_MAX        260

#define BALANCE_MIN_KURUS    ((Kurus)0)
#define BALANCE_MAX_KURUS    ((Kurus)9999999)

#define FEE_SP_KURUS         ((Kurus)5)
#define FEE_NP_KURUS         ((Kurus)10)

#define LIMIT_WITHDRAWAL_KURUS  ((Kurus)50000)
#define LIMIT_TRANSFER_KURUS    ((Kurus)100000)
#define LIMIT_PAYBILL_KURUS     ((Kurus)200000)

#define MAX_ACCOUNTS         1024
#define MAX_TRANSACTIONS     2048
#define MAX_DELETED_IDS      256

#define DEFAULT_ACCOUNTS_FILE      "accounts.csv"
#define DEFAULT_TRANSACTIONS_FILE  "transactions.csv"

typedef enum {
    STATUS_ACTIVE   = 'A',
    STATUS_DISABLED = 'D'
} AccountStatus;

typedef enum {
    PLAN_SP = 0,
    PLAN_NP = 1
} AccountPlan;

typedef enum {
    MODE_NONE     = 0,
    MODE_STANDARD = 1,
    MODE_ADMIN    = 2
} SessionMode;

typedef enum {
    COMPANY_NONE = 0,
    COMPANY_EC   = 1,
    COMPANY_CQ   = 2,
    COMPANY_FI   = 3
} CompanyCode;

typedef enum {
    CMD_UNKNOWN    = 0,
    CMD_LOGIN      = 1,
    CMD_LOGOUT     = 2,
    CMD_WITHDRAWAL = 3,
    CMD_TRANSFER   = 4,
    CMD_PAYBILL    = 5,
    CMD_DEPOSIT    = 6,
    CMD_CREATE     = 7,
    CMD_DELETE     = 8,
    CMD_DISABLE    = 9,
    CMD_CHANGEPLAN = 10
} CommandType;

typedef enum {
    BANK_OK = 0,

    ERR_NO_SESSION = 100,
    ERR_ALREADY_LOGGED_IN,
    ERR_LOGIN_FAILED,
    ERR_UNAUTHORIZED,
    ERR_OWNER_MISMATCH,

    ERR_INVALID_COMMAND = 200,
    ERR_INVALID_ACCOUNT_ID,
    ERR_INVALID_OWNER_NAME,
    ERR_INVALID_AMOUNT,
    ERR_INVALID_COMPANY,

    ERR_ACCOUNT_NOT_FOUND = 300,
    ERR_ACCOUNT_DISABLED,
    ERR_DUPLICATE_ACCOUNT,
    ERR_SAME_ACCOUNT,
    ERR_NEW_ACCOUNT_LOCKED,
    ERR_DELETED_ID_REUSED,
    ERR_ALREADY_NP,

    ERR_WITHDRAWAL_LIMIT = 400,
    ERR_TRANSFER_LIMIT,
    ERR_PAYBILL_LIMIT,

    ERR_INSUFFICIENT_FUNDS = 500,
    ERR_BALANCE_OVERFLOW,

    ERR_FILE_MISSING = 600,
    ERR_FILE_CORRUPT,
    ERR_FILE_WRITE,
    ERR_CAPACITY_EXCEEDED,
    ERR_EOF_ABORT
} BankError;

typedef struct {
    char          id[ACCOUNT_ID_BUF];
    char          owner[OWNER_NAME_BUF];
    AccountStatus status;
    Kurus         balance;
    AccountPlan   plan;
    int           transaction_count;
    bool          created_in_session;
} Account;

typedef struct {
    CommandType command;
    char        account_id[ACCOUNT_ID_BUF];
    char        target_id[ACCOUNT_ID_BUF];
    char        owner[OWNER_NAME_BUF];
    Kurus       amount;
    bool        has_amount;
    CompanyCode company;
} Transaction;

typedef struct {
    Kurus withdrawn_total;
    Kurus transferred_total;
    Kurus paybill_ec_total;
    Kurus paybill_cq_total;
    Kurus paybill_fi_total;
} SessionLimits;

typedef struct {
    SessionMode   mode;
    char          owner[OWNER_NAME_BUF];
    SessionLimits limits;
} Session;

typedef struct {
    Account     accounts[MAX_ACCOUNTS];
    size_t      account_count;

    Transaction transactions[MAX_TRANSACTIONS];
    size_t      transaction_count;

    char        deleted_ids[MAX_DELETED_IDS][ACCOUNT_ID_BUF];
    size_t      deleted_id_count;

    Session     session;

    char        accounts_path[BANK_PATH_MAX];
    char        transactions_path[BANK_PATH_MAX];
} BankState;

#endif
