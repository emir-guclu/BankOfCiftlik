# Kod Gözden Geçirme Notları — Kişi 3 Modülü (`transactions`)

| Alan | Değer |
|---|---|
| İnceleyen | Kişi 2 (Mert) |
| İncelenen | Kişi 3 (Emin) — `include/transactions.h`, `src/transactions.c` |
| Tarih | 2026-12-26 |
| Kaynak belgeler | `docs/console-rules.md`, `docs/error-priority.md` |
| Kapsam | `withdrawal`, `transfer`, `paybill` komutları (FR-02 - FR-04), ücret/bakiye hesabı, oturum limiti entegrasyonu (GR-04) |

## 1. Güçlü Yönler

1. **Rank sırasına tam uyum:** `authorize_account` -> `check_initiator_format` -> format -> hesap durumu -> limit -> bakiye zinciri, `console-rules.md` §3.3'teki 1-5 sıralamasıyla birebir örtüşüyor; `EX-07` serisindeki tüm örnekler (`TC-SM-16`) geçiyor.
2. **Paylaşılan iskelet:** `withdraw`/`transfer`/`paybill` aynı `check_initiator_format`, `cap_amount`, `debit_account` yardımcılarını kullanıyor; kod tekrarı çok düşük.
3. **Taşmasız sınırlama:** `cap_amount`, çok büyük bir tutarı `BALANCE_MAX_KURUS + 1`'e sabitleyerek hem limit hem bakiye kontrolünün `int64_t` taşmasına girmeden doğru şekilde reddetmesini sağlıyor (`TC-WD-49`, `TC-WD-53`).
4. **İki hesaplı işlemde güvenli sıralama:** `transaction_transfer`, hem kaynağın hem hedefin yeni bakiyesini `commit_transaction`'a girmeden önce hesaplıyor; herhangi biri reddedilirse hiçbir hesap değişmiyor (`TC-TR-52`).

## 2. Bulgular

| ID | Önem | Dosya / Fonksiyon | Bulgu | Öneri |
|---|---|---|---|---|
| R3-01 | Düşük | `transaction_withdraw`, `transaction_transfer`, `transaction_paybill` | `authorize_account` içinde `check_initiator_format` bir kez çağrılıp sonucu atılıyor (satır 146), sonra her üç fonksiyon kendi başında `check_initiator_format`'ı tekrar çağırıyor (satır 203, 269, 333). Davranışı bozmuyor (aynı girdiyle aynı sonucu üretiyor) ama format kontrolü her komutta gereksiz yere iki kez çalışıyor. | `authorize_account`'un dönüş değerini (veya format hatasını) saklayıp ikinci çağrıyı kaldırmak kodu biraz sadeleştirir. |
| R3-02 | Bilgi | `commit_transaction` satır 83 | `account == target` kontrolü zaten `check_transfer_accounts` (satır 244) içinde transfer için yapılıyor; `commit_transaction` genel bir fonksiyon olduğu için burada ikinci bir savunma katmanı olarak duruyor (withdrawal/paybill'de `target=NULL` olduğu için hiç tetiklenmiyor). Sorun değil, sadece neden iki yerde kontrol edildiğini açıklayan bir not eklenebilir. | İsteğe bağlı: kısa bir açıklama. |

## 3. Genel Değerlendirme

Modül sağlam ve test kapsamı (171 birim testi + sistem testleri) tüm sınır durumlarını iyi kapsıyor. R3-01 davranışsal bir hata değil, küçük bir verimlilik notu; acil bir düzeltme gerektirmiyor.
