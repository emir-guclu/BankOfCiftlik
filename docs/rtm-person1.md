# Gereksinim İzlenebilirlik Matrisi (RTM) — Kişi 1

Bu belge, Kişi 1'in sorumlu olduğu gereksinimler (`FR-05`, `GR-01`, `GR-02`, `FS-01`, `FS-03`, `GR-06`) için pozitif, negatif ve sınır test eşlemelerini içerir. Ayrıca Kişi 1 tarafından Kişi 2'nin modüllerine eklenen gözden geçirme testleri de son bölümde listelenmiştir.

---

## 1. Gereksinim–Test Eşleme Tablosu

| Gereksinim | Açıklama | Kaynak Kod | Pozitif Testler | Negatif Testler | Sınır Testleri | Durum |
|---|---|---|---|---|---|---|
| **FR-05** | `deposit` (para yatırma): aktif hesaba pozitif tutar yatırma, plan ücreti (`SP`: `0.05` TL, `NP`: `0.10` TL) düşülerek bakiyenin ve işlem sayacının güncellenmesi, `transactions.csv` kaydı | `include/deposit.h`, `src/deposit.c`, `src/main.c` (`handle_deposit`) | `test_authorization_and_status` (admin doğru sahip), `test_np_fee`, `test_ex08_successful_deposit`, `test_ex08_crlf_input`, `test_admin_deposit_prompts_and_messages` | `test_authorization_and_status` (oturum yok, başkasının hesabı, yanlış sahip adı, büyük/küçük harf farkı, olmayan hesap, devre dışı hesap, oturumda açılan kilitli hesap), `test_error_priority`, `test_deposit_locked_new_account`, `test_deposit_auth_priority_and_huge_amount`, `test_invalid_selection_before_login`, `test_eof_during_deposit_discards_changes` | `test_sp_lower_boundary` (`0.04` ret, `0.05` kabul), `test_sp_upper_boundary` (`1000.05` ret, `1000.04` kabul), `test_np_fee` (`0.09` ret, `0.10` kabul), `test_np_fee_lower_boundary`, `test_ex06d_zero_amount_rejected`, `test_ex06i_balance_overflow_rejected`, `test_format_overflow_and_capacity` (`MAX_TRANSACTIONS`) | Geçti |
| **GR-01** | Hesap numarası (`00001`–`99999`, tam 5 rakam) ve sahip adı (1–20 UTF-8 karakter, boşluktan ibaret olamaz, `,`, `"`, `\r`, `\n` içeremez) doğrulaması; şirket kodu (`EC`, `CQ`, `FI`) | `include/validation.h`, `src/validation.c` (`is_valid_account_id`, `is_valid_owner_name`, `parse_company_code`) | `test_account_id_valid` (`00001`, `00042`, `99999`), `test_owner_name_valid` (`Zeynep Kaya`), `test_company_code_valid` (`EC`, `CQ`, `FI`) | `test_account_id_invalid` (`00000`, `0001`, `000001`, `12X45`, `000009`, `" 00001"`, `"00001 "`, `""`), `test_owner_name_invalid_length_and_whitespace` (boş, boşluk, tab), `test_owner_name_invalid_chars_and_utf8` (`,`, `"`, `\n`, `\r`, bozuk UTF-8 baytları), `test_company_code_invalid` (`XX`, `ec`, `Ec`, `ECC`, `"EC "`, `""`) | `test_owner_name_valid` (1 karakter `"A"`, 20 ASCII karakter, 20 Türkçe UTF-8 karakter), `test_owner_name_invalid_length_and_whitespace` (0 ve 21 karakter `"ABCDEFGHIJKLMNOPQRSTU"`), `test_account_id_invalid` (`00000` ve `000009` uzunluk/değer sınırları) | Geçti |
| **GR-02** | Parasal değerlerin tam sayı `Kurus` (`int64_t`) olarak karakter karakter ayrıştırılması; en fazla 2 ondalık basamak; parasal komutlarda pozitiflik, başlangıç bakiyesinde `0` kabulü; taşma tespiti | `include/validation.h`, `src/validation.c` (`parse_amount`) | `test_parse_amount_command_valid` (`0.01`, `10`, `10.5`, `10.50`, `0010.50`), `test_parse_amount_zero_rules` (`allow_zero=true`: `0`, `0.0`, `0.00`, `100000.00`) | `test_parse_amount_invalid_format` (`10.555`, `10.`, `.50`, `-5`, `+5`, `abc`, `1e3`, `10,50`, `" 10"`, `"10 "`, `""`), `test_parse_amount_zero_rules` (`allow_zero=false`: `0`, `0.0`, `0.00`) | `test_parse_amount_command_valid` (`0.01` en küçük pozitif), `test_parse_amount_overflow_and_loops` (`99999999999999999999.99` taşma, `"5"` 1 basamak, `"12"` 2 basamak, `"123456.78"` çok basamak) | Geçti |
| **FS-01** | `accounts.csv` okuma/doğrulama ve çıkışta artan `account_id` sırasıyla kaydetme; eksik/bozuk dosyada mevcut dosyaya dokunmama | `include/file_io.h`, `src/file_io.c` (`load_accounts`, `save_session_files`) | `test_load_one_record`, `test_load_two_records`, `test_load_many_records_with_utf8`, `test_save_sorts_accounts_ascending`, `test_save_and_reload_round_trip` | `test_load_missing_file` (`ERR_FILE_MISSING`, yeni dosya oluşmaz), `test_load_corrupt_files` (9 bozuk fixture: başlık, eksik/fazla sütun, bozuk ID, bozuk UTF-8, bozuk durum/plan/bakiye, yinelenen ID -> `ERR_FILE_CORRUPT`, `account_count = 0`, bayt bazlı değişmezlik) | `test_load_empty_zero_records` (0 kayıt), `test_load_one_record` (1 kayıt), `test_load_two_records` (2 kayıt), `test_load_many_records_with_utf8` (6 kayıt, `0.00` ve `99999.99` bakiye sınırları, Türkçe UTF-8 ad) | Geçti |
| **FS-03** | `transactions.csv` dosyasının yalnızca kabul edilen işlemleri kabul sırasıyla, boş alanları korunarak yazması; işlem yoksa yalnız başlık | `include/file_io.h`, `src/file_io.c` (`save_session_files`) | `test_save_all_transaction_types_in_order` (`withdrawal`, `deposit`, `transfer`, `paybill`, `create`, `delete`, `disable`, `changeplan`), `test_ex08_successful_deposit` | `test_ex06d_zero_amount_rejected`, `test_ex06i_balance_overflow_rejected`, `test_admin_deposit_prompts_and_messages` (reddedilen istekler `transactions.csv`'ye yazılmaz), `test_eof_during_deposit_discards_changes` (EOF'ta eski `transactions.csv` korunur) | `test_save_empty_transactions_header_only` (0 işlem -> yalnızca başlık satırı) | Geçti |
| **GR-06** | Reddedilen hiçbir istekte bellek durumunun (`BankState`), bakiyelerin, sayaçların ve dosyaların değişmemesi; EOF iptalinde dosyaların korunması | `src/deposit.c`, `src/file_io.c`, `src/main.c` | `test_ex08_successful_deposit` (yalnız kabul edilen işlem dosyaya yansır) | `check_rejected` (`test_deposit.c` içinde tüm ret testlerinde `memcmp(&before, &state, sizeof(state)) == 0`), `test_load_corrupt_files`, `test_invalid_selection_before_login`, `test_eof_during_deposit_discards_changes` | `tests/fuzz/fuzz_runner.py` (tohum `20261226`, 150 senaryo, 507 istek, 463 ret — Python gölge modeliyle tam `GR-06` değişmezlik doğrulaması, 0 ihlal) | Geçti |

---

## 2. Kişi 2 Modülü İçin Eklenen Gözden Geçirme Testleri

`tests/unit/test_session_review.c` dosyasında Kişi 2'nin `session` modülü için eklenen 7 ek test:

| Test Fonksiyonu | İlgili Gereksinim | Doğrulanan Davranış |
|---|---|---|
| `test_login_standard_utf8_owner_20_chars` | `GR-01`, `FR-01` | 20 karakterlik Türkçe UTF-8 adla standart kullanıcı girişi |
| `test_login_standard_owner_21_chars_rejected` | `GR-01`, `FR-01` | 21 karakterlik adın `ERR_INVALID_OWNER_NAME` ile reddi ve `MODE_NONE` kalması |
| `test_login_standard_disabled_account_plus_active_account` | `FR-01` | İlk hesabı devre dışı, ikinci hesabı aktif olan kullanıcının giriş yapabilmesi |
| `test_limit_checks_exact_remaining` | `GR-04` | Birikimli günlük limitlerde tam kalan 1 kuruşun kabulü ve 1 kuruş aşımın reddi |
| `test_paybill_limit_cumulative_per_company` | `GR-04`, `FR-04` | Fatura limitlerinin `EC`, `CQ`, `FI` şirketleri için bağımsız birikmesi |
| `test_logout_and_relogin_resets_counters` | `FR-02`, `FR-01` | Çıkış sonrası yeniden girişte işlem ve silinen hesap sayaçlarının sıfırlanması |
| `test_resolve_account_disabled_account_returns_owner_check` | `GR-06`, `FR-01` | Devre dışı hesapta `session_resolve_account` sahiplik kontrolünün çalışması |

---

## 3. Doğrulama Özeti

Derleme bayrakları: `gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude` (sıfır uyarı).

| Test Paketi | Komut / Dosya | Sonuç |
|---|---|---|
| Girdi doğrulama birim testleri | `tests/unit/test_validation.c` | `113/113` geçti |
| Dosya işlemleri birim testleri | `tests/unit/test_file_io.c` | `132/132` geçti |
| `deposit` birim testleri | `tests/unit/test_deposit.c` | `103/103` geçti |
| Kişi 2 gözden geçirme birim testleri | `tests/unit/test_session_review.c` | `30/30` geçti |
| `deposit` sistem (CLI) testleri | `tests/system/test_deposit_cli.py` | `13/13` geçti |
| Deterministik rastgele senaryo testi | `tests/fuzz/fuzz_runner.py --seed 20261226 --scenarios 150` | `150/150` senaryo, `0` hata |
| Mutasyon testleri (Kişi 1) | `mutants/P1-V1.patch`, `P1-D1.patch`, `P1-S1.patch` | `3/3` mutant öldürüldü |
