# Eşli Programlama Kayıtları

Bu belge, `proje5.pdf` kapsamındaki eşli programlama (pair programming) oturumlarının özet kayıtlarını içerir.

## Oturum 1 — Dosya İşlemleri ve `login`/`logout` Akışı

| Alan | Bilgi |
|---|---|
| Tarih | 2026-12-26 |
| Katılımcılar | Kişi 1 (Emir Güçlü) ve Kişi 2 (Mert) |
| Konu | `accounts.csv` / `transactions.csv` okuma-yazma sözleşmesi, UTF-8 sahip adı uzunluğu (`OWNER_NAME_BUF = 81`), `login`/`logout` hata önceliği ve ortak `validation.h` bağlantısı |
| İlgili commit'ler | `63a3c8a`, `f70203e`, `010c53b`, `9c9b0ea`, `1499ead`, `d24e66b`, `58ac203`, `d30a520` |

### Özet ve Kararlar

- Ortak `bank.h` veri tipleri ve `Kurus` (`int64_t`) sabitleri kesinleştirildi; `OWNER_NAME_BUF` Türkçe UTF-8 adlar için 81 bayta genişletildi (`f70203e`).
- `docs/error-priority.md` içindeki 5 seviyeli öncelik sırası `session_check_command` ve `session_resolve_account` fonksiyonlarına uyarlandı (`010c53b`, `9c9b0ea`).
- `file_io.c` içindeki doğrulama yardımcıları `src/validation.c` modülüne taşınarak tek doğruluk kaynağı sağlandı (`d24e66b`).
- `file_io.c` kenar durumları (`0.00` ve `99999.99` sınırları, CRLF/LF uyumu, tampon boyutu) sertleştirildi (`58ac203`).
- `make test` komutuyla tüm birim ve sistem testlerinin tek seferde çalıştırılması doğrulandı (`d30a520`).

---

## Oturum 2 — `deposit` ve Ücret / Bakiye Aralığı Kontrolleri

| Alan | Bilgi |
|---|---|
| Tarih | 2026-12-26 |
| Katılımcılar | Kişi 1 (Emir Güçlü) ve Kişi 3 (Emin) |
| Konu | `deposit` komutu için `GR-03` ücret hesabı (`0.05` / `0.10` TL), `GR-05` bakiye aralığı (`0.00`–`99,999.99` TL), `console-rules.md` prompt ve mesaj uyumu, ortak işlem akışı |
| İlgili commit'ler | `cc4bcd5`, `cd9d5c7`, `2031c0f`, `387a60c`, `b0ba12b`, `c4c7096`, `ef8d43f`, `8627861` |

### Özet ve Kararlar

- `docs/console-rules.md` üzerindeki `PR-*` ve `MS-*` kalıpları tüm parasal komutlarda birebir kullanılacak şekilde hizalandı (`cc4bcd5`, `cd9d5c7`).
- Ücret hesabı ve `0 <= balance + amount - fee <= 9999999` kontrolünün hem `transactions.c` hem `deposit.c` içinde kuruş tam sayısıyla yapılmasına karar verildi (`2031c0f`, `b0ba12b`).
- `deposit` alt/üst sınır ve `GR-06` değişmezlik testleri TDD ile yazıldı (`387a60c`), ardından `handle_deposit` konsol döngüsüne bağlandı (`ef8d43f`).
- Ortak mutasyon çalıştırma betiği (`scripts/run_mutants.py`, `8627861`) üzerine Kişi 1 mutantları entegre edilecek şekilde düzen belirlendi.
