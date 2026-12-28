# Final Rapor — Kişi 1 Bölümleri (Emir Güçlü)

Bu belge, `proje4.pdf` ve `proje5.pdf` kapsamındaki final raporun Kişi 1 sorumluluğundaki bölümlerini özetler.

---

## 1. Test Planı Özeti

Kişi 1'in sorumlu olduğu tüm işlevsel ve genel gereksinimler (`FR-05`, `GR-01`, `GR-02`, `FS-01`, `FS-03`, `GR-06`) test öncelikli geliştirme (TDD) yaklaşımıyla ele alınmıştır:

1. **Beklenen sonuçlar yalnızca şartnameden türetildi:** Tüm birim ve sistem testlerinin beklenen çıktıları `proje4.pdf`, `docs/console-rules.md` ve `docs/error-priority.md` belgelerinden çıkarılmış; program çıktısından kopyalanmamıştır.
2. **Katmanlı test yapısı:**
   - **Birim testleri (`tests/unit/`):** Girdi doğrulama (`test_validation.c`), CSV okuma/yazma ve fixture testleri (`test_file_io.c`), `deposit` sınır/ücret/öncelik/değişmezlik testleri (`test_deposit.c`) ve Kişi 2'nin oturum modülü için ek gözden geçirme testleri (`test_session_review.c`).
   - **Sistem (CLI) testleri (`tests/system/test_deposit_cli.py`):** Gerçek `bank.exe` üzerinde `EX-08`, `EX-06d`, `EX-06i`, `SP`/`NP` sınırları, admin/standart prompt sırası, CRLF uyumu, EOF iptali ve `accounts.csv`/`transactions.csv` bayt karşılaştırmaları.
   - **Deterministik fuzz testi (`tests/fuzz/fuzz_runner.py`):** Sabit tohum (`20261226`) ile üretilen 150 rastgele senaryo üzerinde çökme, protokol ve `GR-06` değişmezlik denetimi.
3. **Derleme standardı:** Tüm C kaynak ve test dosyaları `gcc -std=c11 -Wall -Wextra -Wpedantic` ile **sıfır uyarı** vererek derlenmektedir.

Ayrıntılı gereksinim–test eşlemesi için [rtm-person1.md](rtm-person1.md) dosyasına bakılabilir.

---

## 2. Tasarım ve Ekip Çalışması Özeti

### 2.1 Mimari ve Modül Kararları
- **Kuruş tam sayı aritmetiği (`Kurus = int64_t`):** Hiçbir modülde `float` veya `double` kullanılmamış, parasal tutarlar `parse_amount` ile karakter karakter okunmuştur.
- **Tek doğruluk kaynağı (`validation.h/.c`):** Başlangıçta `file_io.c` içinde bulunan hesap numarası ve sahip adı kontrolleri `src/validation.c` modülüne taşınmıştır.
- **UTF-8 uyumu:** `OWNER_NAME_MAX_LEN = 20` karakter ve `OWNER_NAME_BUF = 81` bayt sınırı ile Türkçe karakterler doğru kod noktası sayısıyla doğrulanmaktadır.
- **5 seviyeli hata önceliği ve `GR-06`:** `deposit` işleminde önce doğrulama, yetki, biçim, durum ve bakiye/ücret kontrolleri yapılmakta; reddedilen hiçbir istekte bellek veya dosya durumu değişmemektedir.

### 2.2 Eşli Programlama ve Kod Gözden Geçirme
- **Kişi 1 – Kişi 2 eşli oturumu:** `accounts.csv` / `transactions.csv` sözleşmesi, UTF-8 sahip adı uzunluğu, `login`/`logout` hata önceliği ve `validation.h` bağlantısı ortaklaştırıldı (`docs/pairing-logs.md`).
- **Kişi 1 – Kişi 3 eşli oturumu:** `deposit` ücret/bakiye aralığı (`GR-03`, `GR-05`), konsol mesaj kalıpları ve ortak mutasyon çalıştırma düzeni hizalandı (`docs/pairing-logs.md`).
- **Kişi 2 kod gözden geçirme:** `include/session.h`, `src/session.c`, `include/account.h` ve `src/account.c` incelendi; 7 bulgu (`R2-01`–`R2-07`, en önemlileri `MAX_TRANSACTIONS` sınır kontrolü ve taşmasız limit karşılaştırması) belgelendi (`docs/review-person2.md`) ve 7 ek birim testi (`tests/unit/test_session_review.c`) eklendi.

---

## 3. Beyaz Kutu, Mutasyon ve Fuzz Bulguları

### 3.1 Beyaz Kutu Analizi (`docs/whitebox-person1.md`)
- **Döngü kapsamı:**
  - `read_accounts` kayıt okuma döngüsü için **0, 1, 2 ve 6 (çok) yineleme** fixture tabanlı birim testlerle kapsanmıştır (`accounts_empty.csv`, `accounts_one.csv`, `accounts_two.csv`, `accounts_many.csv`).
  - `parse_amount` lira basamak döngüsünde 0 yineleme `text[0]` rakam kontrolü nedeniyle yapısal olarak yürütülemez; **1, 2 ve çok yineleme** kapsanmıştır. Kuruş basamak döngüsünde **0 (`10.`), 1 (`10.5`), 2 (`10.50`) ve 3. yinelemede çıkış (`10.555`)** durumlarının tamamı kapsanmıştır.
- **`parse_amount` CFG analizi:**
  - Düğüm sayısı `N = 35`, kenar sayısı `E = 50`, karar düğümü sayısı `P = 16`, McCabe karmaşıklığı **`V(G) = 17`**.
  - `17` bağımsız yoldan **`13` tanesi yürütülebilir**, **`4` tanesi (`P4`, `P14`, `P15`, `P16`) yapısal olarak yürütülemez**.
  - Yürütülebilir `13` yolun tamamı (**`13/13` — %100**) ve `34` temel bloğun tamamı (**`34/34` — %100**) `test_validation.c` ile doğrudan kapsanmıştır (`P2`, `P6`, `P12`, `P17` ve `B26` dahil).

### 3.2 Mutasyon Testi (`mutants/person-1.md`)
Aynı özgün taban kod üzerinde (`10a9076`) tek değişiklikli 3 mutant oluşturuldu ve `scripts/run_mutants.py` ile doğrulandı:

| Mutant | Tür | Değişiklik | Yakalayan Testler | Sonuç |
|---|---|---|---|---|
| `P1-V1` | Değer | `OWNER_NAME_MAX_LEN`: `20 -> 21` | `test_validation.c:36`, `test_session_review.c:82` (2 kontrol) | Öldürüldü |
| `P1-D1` | Karar | `is_valid_account_id`: `len != ACCOUNT_ID_LEN` -> `len < ACCOUNT_ID_LEN` | `test_validation.c:17, 19, 21` (3 kontrol, `"000009"` dahil) | Öldürüldü |
| `P1-S1` | Deyim | `check_deposit_balance`: `*out_balance = balance + amount - fee;` satırı silindi | `test_deposit.c` + `test_deposit_cli.py` | Öldürüldü |

- **Kişi 1 mutasyon skoru:** `3` geçerli, `0` eşdeğer, `3` öldürüldü (**%100.0**).
- **Ekip geneli:** `9` geçerli, `0` eşdeğer, `9` öldürüldü (**%100.0**).

### 3.3 Deterministik Fuzz Testi (`docs/fuzz-report.md`)
- **Tohum ve üreteç:** `20261226`, `Python random.Random`.
- **Kapsam:** 5 farklı kategoriden (`admin-mixed`, `eof-mid-command`, `prelogin-and-eof`, `rejection-only`, `standard-mixed`) 30'ar olmak üzere toplam **150 senaryo** ve **507 istek** (`44` kabul, `463` ret).
- **Sonuç:** **0 hata.** Çökme, zaman aşımı, boş olmayan `stderr`, protokol ihlali veya `GR-06` değişmezlik ihlali gözlenmedi.

---

## 4. Bireysel Katkı Özeti (Kişi 1)

| Alan | Teslim Edilen Dosyalar |
|---|---|
| Dokümantasyon | `README.md`, `docs/console-rules.md` (B-2 notu), `docs/rtm-person1.md`, `docs/report-person1.md` |
| Girdi doğrulama (`GR-01`, `GR-02`) | `include/validation.h`, `src/validation.c`, `tests/unit/test_validation.c` (`113/113`) |
| Dosya işlemleri (`FS-01`, `FS-03`) | `include/file_io.h`, `src/file_io.c`, `tests/fixtures/*.csv`, `tests/unit/test_file_io.c` (`132/132`) |
| Para yatırma (`FR-05`, `GR-03`, `GR-05`, `GR-06`) | `include/deposit.h`, `src/deposit.c`, `src/main.c` (`handle_deposit`), `tests/unit/test_deposit.c` (`103/103`), `tests/system/test_deposit_cli.py` (`13/13`) |
| Fuzz testi | `tests/fuzz/fuzz_runner.py`, `docs/fuzz-report.md` |
| Beyaz kutu ve mutasyon | `docs/whitebox-person1.md`, `mutants/P1-V1.patch`, `mutants/P1-D1.patch`, `mutants/P1-S1.patch`, `mutants/person-1.md` |
| Kod gözden geçirme ve eşli çalışma | `docs/review-person2.md`, `tests/unit/test_session_review.c` (`30/30`), `docs/pairing-logs.md` |

Temiz derleme (`gcc -std=c11 -Wall -Wextra -Wpedantic`) ve tüm Kişi 1 birim/sistem testleri tek seferde uyarı ve hata olmadan geçmiştir (`113 + 132 + 103 + 30 = 378` C birim kontrolü ve `13` CLI sistem testi).
