# Yanıt — Kod Gözden Geçirme Notları (`docs/review-person2.md`)

| Bulgu | Durum | Not |
|---|---|---|
| R2-01 | Düzeltildi | `account_create`, `account_delete`, `account_disable`, `account_change_plan` artık mutasyondan önce `state->transaction_count == MAX_TRANSACTIONS` kontrolü yapıyor. |
| R2-02 | Değiştirilmedi | `cap_amount` (Kişi 3) her çağrıyı `amount <= BALANCE_MAX_KURUS + 1` ile sınırlıyor ve `MAX_TRANSACTIONS` bir oturumdaki toplam işlem sayısını sınırlıyor; bu ikisi birlikte `total + amount` ifadesinin `int64_t` sınırına asla yaklaşmayacağını garanti ediyor. Ayrıca bu satır `mutants/P2-D1.patch`'in hedefi; formunu değiştirmek o kayıtlı mutantı geçersiz kılardı. |
| R2-03 | Düzeltildi | `parse_initial_balance`/`accumulate_capped` kaldırıldı; `account_create` artık `validation.h`'deki ortak `parse_amount(text, true, &balance, &overflow)` fonksiyonunu kullanıyor. |
| R2-04 | Düzeltildi | `session_resolve_account` artık admin modda `entered_owner == NULL` durumunda `ERR_OWNER_MISMATCH` döndürüyor, `strcmp`'e NULL geçmiyor. |
| R2-05 | Kabul edildi, değiştirilmedi | `session_login` başarısız olduğunda `state->session.mode` `MODE_NONE` kalıyor; bir sonraki `login` denemesi `load_accounts` ile `state->account_count`'u sıfırdan dolduruyor, bu yüzden gözlemlenebilir bir hata yok. Küçük bir temizlik olur ama şu an davranışı etkilemiyor. |
| R2-06 | Düzeltildi | `account.c` artık `file_io.h` yerine doğrudan `validation.h` include ediyor. `session.c` hem `load_accounts`/`save_session_files` (`file_io.h`) hem `is_valid_owner_name` (`validation.h`, `file_io.h` üzerinden) kullandığı için oradaki include değiştirilmedi. |
| R2-07 | Kabul edildi, belgelendi | Sıra bilinçli bir tercih: `error-priority.md`'deki "bir kontrol yalnızca verisi kullanılabilir olduğunda çalışır" kuralı gereği, girilen owner adının biçimi (rank 2) geçersizse ona anlamlı bir eşleşme kontrolü (rank 1) yapılamaz; bu yüzden biçim kontrolü önce geliyor. |

Tüm testler (`make test`: 739 birim kontrolü + 30 sistem testi) düzeltmelerden sonra geçiyor; `test_session_review.c`'deki 30 test dahil.
