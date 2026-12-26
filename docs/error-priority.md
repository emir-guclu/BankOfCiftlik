# Error Priority (GR-06)

When a single request breaks more than one rule at once (e.g. the user has
no permission **and** the balance would be insufficient), the program must
report exactly one error — the first one hit in the order below — and must
leave every balance, account record, counter and transaction file
unchanged. No fee is charged regardless of which rule failed.

## Priority order

1. **Session / authorization** — no active session, wrong command before
   login, standard user attempting an admin-only command, or an admin/owner
   mismatch on a monetary or admin command.
2. **Input format** — malformed command, account number, name, amount or
   company code (wrong shape, not a business-rule question yet).
3. **Account existence / status** — account number not found, account
   disabled where an active one is required, duplicate number on `create`,
   source and target identical on `transfer`.
4. **Session limit** — cumulative withdrawal/transfer/per-company bill
   total would be exceeded for the logged-in customer (administrators are
   exempt, so this step is skipped for them).
5. **Balance range after fees** — the resulting balance (source, target, or
   both for a transfer) would fall outside 0.00–99,999.99 TL once the
   amount and fee are applied.

Rationale for the order: you cannot evaluate *whether* a request is
well-formed until you know a session exists to evaluate it in (1 before
2); you cannot check whether an account can send/receive money until you
know the input even names a real, eligible account (2 before 3); session
limits are a property of the customer regardless of the specific account's
balance, so they are checked before the final arithmetic check that
depends on the account's current balance (4 before 5).

## Worked examples

| Request | Rules broken | Reported error |
|---|---|---|
| Standard user runs `delete` | Authorization + (possibly) account existence | Authorization (rule 1) |
| `withdrawal 12X45 50.00` before login | Session + input format | Session (rule 1) |
| Logged-in standard user: `withdrawal 00009 50.00` where `00009` does not exist, and the user is also over their session limit on other accounts | Account existence + limit | Account existence (rule 3) |
| Active session, well-formed `withdrawal 00001 300.00`, account exists and active, but this would both exceed the session limit and leave a negative balance | Limit + balance range | Limit (rule 4) |

## Test obligation

Every pairwise combination of adjacent-priority rules above (1-vs-2,
2-vs-3, 3-vs-4, 4-vs-5) must have at least one test case asserting that
the higher-priority error is the one shown, with the lower-priority
violation also present in the same input. This is tracked in the RTM
alongside GR-06.
