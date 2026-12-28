# Final Rapor — Kişi 2 Bölümleri (Mert)

Bu belge, `proje4.pdf` ve `proje5.pdf` kapsamındaki final raporun Kişi 2 sorumluluğundaki bölümlerini özetler.

---

## 1. Test Planı Özeti

Kişi 2'nin sorumlu olduğu tüm işlevsel ve genel gereksinimler (`FR-01`, `FR-06` - `FR-10`, `GR-04`, `GR-06`) test öncelikli şekilde ele alınmıştır:

1. **Beklenen sonuçlar yalnızca şartnameden türetildi:** Tüm birim testlerinin beklenen çıktıları `proje4.pdf`, `docs/console-rules.md` ve `docs/error-priority.md` belgelerinden çıkarılmıştır.
2. **Katmanlı test yapısı:**
   - **Birim testleri (`tests/unit/`):** Oturum ve yetki kontrolü (`test_session.c`), hesap arama ve yetki çözümleme (`test_account.c`), GR-04 oturum limiti sayaçları (`test_limits.c`), ve `create`/`delete`/`disable`/`changeplan` komutlarının her biri için ayrı dosyalar (`test_account_create.c`, `test_account_delete.c`, `test_account_disable.c`, `test_account_changeplan.c`).
   - **Sistem (CLI) testleri:** Kendi komutlarım `tests/system/test_monetary_commands.py`'daki EX-01/EX-02 tabanlı senaryolarla (örn. `TC-SM-01`, `TC-SM-05`) dolaylı olarak da doğrulanıyor; ayrıca `main.c`'ye her komutu bağladıktan hemen sonra elle (manuel) EX-02 senaryosunu uçtan uca çalıştırıp çıktıyı şartnameyle birebir karşılaştırdım.
3. **Derleme standardı:** Tüm katkılarım `gcc -std=c11 -Wall -Wextra -Wpedantic -Werror` ile sıfır uyarı vererek derlenmektedir (bu süreçte paylaşılan `session.c`/`file_io.c` dosyalarındaki eksik satır sonlarını da düzelttim, bkz. bölüm 4).

Ayrıntılı gereksinim-test eşlemesi (ekip genelinde, 19/19 gereksinim test edilmiş) için [rtm.md](rtm.md) dosyasına bakılabilir — bu matrisin birleştirilmesi Kişi 2'nin ortak görevlerinden biridir.

---

## 2. Tasarım ve Ekip Çalışması Özeti

### 2.1 Mimari ve Modül Kararları

- **Yetki/sahiplik tek noktadan:** `session_resolve_account`, admin modda girilen owner adının hesap sahibiyle eşleşmesini, standart modda ise oturum sahibinin hesabı olmasını tek bir fonksiyonda kontrol eder; hem kendi admin komutlarım hem Kişi 3'ün parasal komutları bu fonksiyonu kullanır.
- **Limit sayaçları paylaşılan arayüz olarak tasarlandı:** `session_check_withdrawal_limit` / `session_add_withdrawal` (ve transfer/paybill eşleniği), GR-04'ü uygulayan kontrol+kayıt çifti olarak yazıldı; Kişi 3'ün `transactions.c`'si bunları doğrudan kullanıyor — ek bir entegrasyon adımı gerekmedi.
- **Hesap yaşam döngüsü:** `account_create`/`account_delete`/`account_disable`/`account_change_plan`, `console-rules.md` §3.3'teki rank sırasını (yetki -> biçim -> varlık/durum -> limit -> bakiye -> kapasite) birebir uygular; yeni oluşturulan hesap aynı oturumda kilitli kalır (`created_in_session`), silinen numara tekrar kullanılamaz (`deleted_ids`).
- **Ortak doğrulama kaynağı:** Kod gözden geçirme sonrası kendi `parse_initial_balance` kopyamı kaldırıp Kişi 1'in `validation.h`'deki `parse_amount` fonksiyonuna geçtim (bkz. 2.2).

### 2.2 Eşli Programlama ve Kod Gözden Geçirme

- **Kişi 1 - Kişi 2 eşli oturumu:** `accounts.csv`/`transactions.csv` sözleşmesi, UTF-8 sahip adı uzunluğu, `login`/`logout` hata önceliği ve ortak `validation.h` bağlantısı hizalandı (`docs/pairing-logs.md`, Oturum 1).
- **Kişi 2 - Kişi 3 eşli oturumu:** Görev paylaşımında planlanmıştı ("Limit kontrolünün para komutlarına bağlanması"); entegrasyon git üzerinden paralel geliştirmeyle kendiliğinden sorunsuz gerçekleşti (Kişi 3'ün `transactions.c`'si benim `session_check_*_limit`/`session_add_*` fonksiyonlarımı ilk denemede doğru kullandı), ancak **ayrı, kayıtlı bir eşli programlama oturumu henüz yapılmadı** — bu, teslimden önce tamamlanması gereken açık bir madde.
- **Kişi 3'ün kodunu gözden geçirdim:** `transactions.c`'yi (`withdraw`/`transfer`/`paybill`) inceleyip 2 bulgu yazdım (`docs/review-person3.md`): R3-01 (format kontrolünün gereksiz iki kez çağrılması, davranış hatası değil) ve R3-02 (bilgi notu).
- **Kişi 1, benim kodumu gözden geçirdi:** `session.c`/`account.c` için 7 bulgu yazdı (`docs/review-person2.md`) ve 7 ek test ekledi (`tests/unit/test_session_review.c`, 30/30 geçiyor). Bulgulara yanıtım ve yaptığım düzeltmeler `docs/review-person2-response.md`'de: en önemlisi **R2-01** (`MAX_TRANSACTIONS` sınır kontrolü eksikti, gerçek bir hataydı, düzeltildi) ve **R2-03** (ortak `parse_amount`'a geçiş).

---

## 3. Beyaz Kutu ve Mutasyon Bulguları

### 3.1 Beyaz Kutu Analizi (`docs/account-session-white-box.md`)

- **Deyim kapsamı:** `gcov` ile ölçüldü — `session.c` **127/127 (%100)**, `account.c` **150/151 (%99.34)**. Kalan tek satır (`accumulate_capped`'in eski `length == 0` dalı — not: bu fonksiyon kod gözden geçirme sonrası kaldırıldı, bulgu ölçüm anındaki koda aittir) çağıranların ön kontrolleri nedeniyle yapısal olarak yürütülemezdi.
- **Karar kapsamı:** Her `if` bloğu tek koşullu ve koşulsuz `return` içerdiği için deyim kapsamı doğrudan karar kapsamını kanıtlıyor; ayrıca üç özel durum (ternary, döngü-içi `if`, doygunluk dalı) ayrı ayrı doğrulandı.
- **`account_create` CFG analizi:** 7 ardışık karar, döngüsüz yapı; McCabe karmaşıklığı **`V(G) = 8`**, **8 bağımsız yolun tamamı** (`P1`-`P8`) yürütülebilir ve mevcut testlere bağlandı. İlk ölçümde bulunan 5 gerçek boşluk (silinen-ID döngüsü tükenmesi, büyük sayı doygunluğu, hatalı kesir hanesi, `delete`'te kapasite aşımı) kapatılarak testlere eklendi.

### 3.2 Mutasyon Testi (`mutants/person-2.md`)

Görev belgesindeki önerilen 3 mutasyon uygulandı ve `scripts/run_mutants.py` ile doğrulandı:

| Mutant | Tür | Değişiklik | Yakalayan Testler | Sonuç |
|---|---|---|---|---|
| `P2-V1` | Değer | `account_create`: yeni hesabın `transaction_count`'u `1` yerine `0` | `test_account_create.c` (1 kontrol), `test_deposit_locked_new_account`, `TC-SM-18` | Öldürüldü |
| `P2-D1` | Karar | `session_check_withdrawal_limit`: `total + amount > limit` yerine `>=` | `test_limits.c` (2 kontrol), `TC-SM-07` ve 13 diğer sistem/birim testi | Öldürüldü |
| `P2-S1` | Deyim | `session_add_withdrawal`: toplamı güncelleyen satır kaldırıldı | `test_limits.c` (1 kontrol), `TC-SM-07` ve 15 diğer test | Öldürüldü |

- **Kişi 2 mutasyon skoru:** `3` geçerli, `0` eşdeğer, `3` öldürüldü (**%100.0**).
- **Ekip geneli:** `9` geçerli, `0` eşdeğer, `9` öldürüldü (**%100.0**, durum: "complete set of mutants").

---

## 4. Bireysel Katkı Özeti (Kişi 2)

| Alan | Teslim Edilen Dosyalar |
|---|---|
| Dokümantasyon | `docs/test-plan.md`, `docs/error-priority.md`, `docs/rtm.md` (ekip RTM'si birleştirildi), `docs/report-person2.md` |
| Oturum/yetki/limit altyapısı (`FR-01`, `GR-04`) | `include/session.h`, `src/session.c`, `tests/unit/test_session.c` (`75/75`), `tests/unit/test_limits.c` (`18/18`) |
| Hesap yönetimi komutları (`FR-06` - `FR-09`) | `include/account.h`, `src/account.c`, `src/main.c` (`handle_create`/`handle_delete`/`handle_disable`/`handle_changeplan`), `tests/unit/test_account.c` (`4/4`), `test_account_create.c` (`19/19`), `test_account_delete.c` (`15/15`), `test_account_disable.c` (`13/13`), `test_account_changeplan.c` (`14/14`) |
| Ortak test aracı | `Makefile` (`make test`: tek komutla build + tüm C birim testleri + Python sistem testleri) |
| Beyaz kutu ve mutasyon | `docs/account-session-white-box.md`, `mutants/P2-V1.patch`, `mutants/P2-D1.patch`, `mutants/P2-S1.patch`, `mutants/person-2.md` |
| Kod gözden geçirme | `docs/review-person3.md` (Kişi 3'ü inceledim), `docs/review-person2-response.md` (Kişi 1'in bulgularına yanıt + düzeltmeler) |
| Ekip içi düzeltmeler | `transactions.c`'deki tekrar eden `find_account` tanımının kaldırılması (link hatasına yol açıyordu); `session.c`/`file_io.c`'deki eksik satır sonlarının düzeltilmesi (`-Werror` build'ini kırıyordu) |

Temiz derleme (`gcc -std=c11 -Wall -Wextra -Wpedantic -Werror`) ve tüm Kişi 2 birim testleri tek seferde uyarı ve hata olmadan geçmiştir (`75 + 4 + 18 + 19 + 15 + 13 + 14 = 158` C birim kontrolü). `make test` çalıştırıldığında ekibin tamamı için `739` birim kontrolü ve `30` sistem testi geçmektedir.

## 5. Açık Kalan Maddeler

- Kişi 2 - Kişi 3 arasında ayrı, kayıtlı bir eşli programlama oturumu henüz yapılmadı (bkz. 2.2).

---

## 6. Onay ve İmza

- **Onaylayan:** Mert Can Şiran — **439180** (Kişi 2)
- **GitHub:** https://github.com/Mertcansrn
- **Durum:** İncelendi ve onaylandı (`docs/report-person2.md`, `docs/account-session-white-box.md`, `docs/rtm.md` kontrol edildi; `delete`/`disable`/`changeplan` sistem testleri bu aşamada zorunlu olmadığı için kapsam dışı bırakıldı).
