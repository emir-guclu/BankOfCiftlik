# Konsol Arayuzu Yeniden Tasarimi - Gorev Plani

| Alan        | Deger                                                  |
|-------------|--------------------------------------------------------|
| Tarih       | 2026-12-26                                             |
| Teslim      | 2026-12-29 09:00                                       |
| Savunma     | 2026-12-30 09:00                                       |
| Durum       | Taslak                                                 |

## 1. Mevcut Durum

Simdi program su sekilde calisiyor:

```
Enter command:
login
Enter role (standard/admin):
standard
Enter owner name:
Ahmet
OK: Logged in as standard user Ahmet.
Enter command:
deposit
...
```

- Menu yok, banner yok, numara yok
- Kullanici tam komut adini yazmak zorunda (orn. `withdrawal`, `changeplan`)
- Cikmak icin `logout` yazmak veya Ctrl+Z (EOF) gerekiyor
- Yanlislikla kullanici bilmedigi komutu yazamaz, ama kesfedilebilirlik sifir

## 2. Hedef Tasarim

### 2.1 Baslangic Ekrani (login oncesi)

```
=== Bank of Ciftlik ===

[1] Login
[0] Exit
Select: 
```

- Kullanici `1` yazarsa login akisina girer
- Kullanici `0` yazarsa program temiz cikar (exit 0)
- Gecersiz giris: "Invalid selection. Try again." ve menu tekrar gosterilir

### 2.2 Login Akisi (degismiyor)

```
Enter role (standard/admin):
standard
Enter owner name:
Ahmet
OK: Logged in as standard user Ahmet.
```

Login parametreleri ayni kalir. Sadece `login` yazma adimi kalkar, numara secimi login'i tetikler.

### 2.3 Standard Kullanici Menusu

```
--- Ahmet's Menu ---
[1] Withdrawal
[2] Transfer
[3] Pay Bill
[4] Deposit
[0] Logout
Select: 
```

### 2.4 Admin Menusu

```
--- Admin Menu ---
[1] Withdrawal    [5] Create Account
[2] Transfer      [6] Delete Account
[3] Pay Bill      [7] Disable Account
[4] Deposit       [8] Change Plan
[0] Logout
Select: 
```

### 2.5 Parametre Girisi (degismiyor)

Numara secildikten sonra mevcut parametre prompt'lari **aynen** kalir:

```
Select: 4
Enter account number:
00001
Enter amount:
500.00
OK: Deposited 500.00 TL to account 00001. Fee: 0.05 TL. Balance: 1999.95 TL.
```

### 2.6 Hata ve Basari Mesajlari (degismiyor)

Tum `OK: ...` ve `ERROR [...]: ...` mesajlari aynen kalir. Sadece menu gosterim metni ekleniyor.

### 2.7 EOF Davranisi

- Herhangi bir prompt'ta EOF gelirse mevcut davranis aynen devam eder (ERR_EOF_ABORT)
- Menu prompt'unda EOF gelirse: oturumu yoksa exit 0, oturumu varsa abort

---

## 3. Degisecek Dosyalar

### 3.1 Kod Degisiklikleri

| Dosya | Degisiklik | Etki |
|-------|-----------|------|
| `src/main.c` | Menu gosterim fonksiyonlari, `main()` dongusu, numara-komut esleme | Buyuk |
| `src/session.c` | `parse_command` artik numara da kabul etmeli VEYA tamamen kaldirilip main.c'de numara->CommandType esleme yapilmali | Orta |
| `include/bank.h` | Gerekirse yeni sabitler (menu numaralari) | Kucuk |
| `docs/console-rules.md` | CR-05, CR-06 kurallari guncellenmeli, menu formati eklenmeli | Orta |
| `README.md` | Konsol kullanim ornegi guncellenmeli | Kucuk |

### 3.2 Test Degisiklikleri

| Dosya | Degisiklik | Etki |
|-------|-----------|------|
| `tests/system/test_deposit_cli.py` (~327 satir) | Girdi: `deposit\n` -> `4\n`, beklenen cikti: menu satirlari eklenmeli | Buyuk |
| `tests/system/test_monetary_commands.py` (~428 satir) | Ayni: komut ismi -> numara, cikti: menu satirlari | Buyuk |
| `tests/fuzz/fuzz_runner.py` (~696 satir) | Komut gonderme mantigi: isim -> numara, cikti karsilastirma | Buyuk |
| `tests/unit/test_session.c` | `parse_command` testleri: numara girdi eklenmeli veya fonksiyon degistiyse testler uyarlanmali | Orta |
| Diger birim testler | Degismez (dogrudan C fonksiyonlarini cagiriyor, konsola dokunmuyor) | Yok |

### 3.3 Degismeyecek Dosyalar

- `src/validation.c`, `src/file_io.c`, `src/deposit.c` - is mantigi ayni
- `src/account.c`, `src/transactions.c` - is mantigi ayni
- `include/validation.h`, `include/file_io.h`, `include/deposit.h` vb. - arayuz ayni
- `tests/unit/test_validation.c`, `test_file_io.c`, `test_deposit.c` vb. - fonksiyon cagrilari ayni
- `data/accounts.csv`, `data/transactions.csv` - format ayni
- `mutants/` - mutantlar kaynak fonksiyonlara uygulanir, menu'yu etkilemez (ama mutant testleri tekrar calistirilmali)
- `docs/whitebox-*.md` - CFG analizleri is mantigi fonksiyonlarinda, main.c'de degil
- `docs/error-priority.md` - hata oncelikleri ayni

---

## 4. Gorev Dagilimi

### Kisi 1 (Emir) - Cekirdek UI + Deposit Testleri

**Tahmini sure: 3-4 saat**

- [x] 1.1 `main.c`'de menu gosterim fonksiyonlari yaz: `show_pre_login_menu()`, `show_standard_menu(owner)`, `show_admin_menu()` — `src/main.c`
- [x] 1.2 `main()` dongusunu yeniden yaz: pre-login menu -> login -> post-login menu -> numara ile komut secimi — `src/main.c`
- [x] 1.3 Numara -> CommandType esleme fonksiyonu yaz: `selection_to_command(input, is_admin)` — `src/main.c`
- [x] 1.4 `0` secimi ile temiz cikis (login oncesi exit 0, login sonrasi logout) — `src/main.c`
- [x] 1.5 Gecersiz secim mesaji: "Invalid selection. Try again." — `src/main.c`
- [x] 1.6 `test_deposit_cli.py` guncelle: girdi satirlarinda `deposit` -> `4`, beklenen ciktida menu satirlari ekle — `tests/system/test_deposit_cli.py` (13/13 gecti)
- [x] 1.7 `console-rules.md` guncelle: CR-05, CR-06 kurallarini yeni menu formatina uyarla, menu formati dokumante et — `docs/console-rules.md`
- [x] 1.8 Derleme (0 uyari) + birim testler (705/705 kontrol gecti) dogrulandi

**Not:** `parse_command` fonksiyonu eskisi gibi komut adlarini da kabul etmeye devam ediyor (geriye uyumluluk). Menu sadece numara gosterir ama kullanici isim de yazabilir. Bu sekilde birim testlerde degisiklik minimuma iner.

### Kisi 2 - Session/Account Testleri + Fuzz

**Tahmini sure: 3-4 saat**

- [x] 2.1 `parse_command`'a numara destegi ekle: "1"-"8" -> ilgili CommandType — `src/session.c`
      **Atlandi (geregi yok):** `main.c`'deki `selection_to_command` (gorev 1.3, Kisi 1) numara->CommandType eslemesini admin-farkinda sekilde zaten yapiyor ve `parse_command`'i yalnizca isim yazilirsa (geriye uyumluluk) cagiriyor. `parse_command`'a ayrica numara eklemek hic calismayacak olu kod olurdu (main.c tek haneli girdiyi `parse_command`'a hic ulastirmiyor). Karar: `parse_command` isim-bazli kalsin.
- [x] 2.2 `test_session.c`'de `parse_command` icin numara girdi testleri ekle — `tests/unit/test_session.c`
      **Uyarlandi:** Numara->komut eslemesi `main.c`'de `static` oldugu icin birim testle dogrudan erisilemiyor; onun yerine `tests/system/test_menu_navigation.py` eklendi (gercek binary'yi numarali secimlerle calistirip standart/admin menu yonlendirmesini, gecersiz secim mesajini ve EOF davranisini dogruluyor).
- [x] 2.3 `fuzz_runner.py` guncelle: komut gonderirken isim yerine numara kullan, beklenen ciktida menu satirlarini hesaba kat — `tests/fuzz/fuzz_runner.py` (banner/menu/`Select:`/`Invalid selection` satirlarini tanıyan `is_allowed_line()`, gercek komutlar artik numarayla gonderiliyor, `BAD_COMMANDS` hala isimle; ayrica gercek bir bulgu: login-oncesi EOF artik exit 0 (plan 2.7'ye gore dogru), `eof-mid-command` (oturum varken EOF) hala exit 1 — eski runner hepsini exit 1 bekliyordu, duzeltildi)
- [x] 2.4 Fuzz testini calistir, 150 senaryo 0 hata oldugundan emin ol, `docs/fuzz-report.md` guncelle (150 senaryo / 507 istek / 44 kabul / 463 ret / 0 hata — Kisi 1'in raporundaki sayilarla birebir ayni; ek olarak 300 senaryoluk farkli bir tohumla (777) da 0 hata dogrulandi)
- [x] 2.5 Mutant testlerini tekrar calistir (9/9 killed oldugundan emin ol) — `scripts/run_mutants.py` (menu degisikliginden sonra da 9/9 killed, skor %100, `mutants/results.md` guncellendi)
- [x] 2.6 `README.md` konsol kullanim ornegini guncelle — `README.md` (yanlis olan "No banner, menu..." cumlesi duzeltildi; gercek binary'den alinan tam ornek oturum ve numara-komut tablosu eklendi)

### Kisi 3 - Monetary Sistem Testleri + Regresyon

**Tahmini sure: 3-4 saat**

- [x] 3.1 `test_monetary_commands.py` guncelle: `withdrawal` -> `1`, `transfer` -> `2`, `paybill` -> `3`, `deposit` -> `4` ve admin komutlari `5`-`8` — `tests/system/test_monetary_commands.py`
- [x] 3.2 Beklenen ciktilarda menu satirlarini ekle — `tests/system/test_monetary_commands.py`
- [x] 3.3 Regresyon branch'inde (`regression/withdrawal-limit-750`) menu degisikligini uygula ve regresyon testlerini calistir
- [x] 3.4 Proje4.pdf $4.3'teki ornek oturumu yeni menu formatiyla bastan sona calistir, beklenen sonuclari dogrula (00001=1149.85, 00002=400.00, 00003=50.00 — birebir eslesti)
- [x] 3.5 Son entegrasyon testi: derle (0 uyari) + 15 birim test suite (705+ kontrol) + 13 deposit CLI + 18 monetary CLI + 150 fuzz senaryo + 9/9 mutant killed — tumu gecti

---

## 5. Numara-Komut Esleme Tablosu

| Numara | Komut | Kimler gorebilir |
|--------|-------|-----------------|
| 1 | withdrawal | Standard + Admin |
| 2 | transfer | Standard + Admin |
| 3 | paybill | Standard + Admin |
| 4 | deposit | Standard + Admin |
| 5 | create | Sadece Admin |
| 6 | delete | Sadece Admin |
| 7 | disable | Sadece Admin |
| 8 | changeplan | Sadece Admin |
| 0 | logout | Standard + Admin |

**Login oncesi menu:**

| Numara | Islem |
|--------|-------|
| 1 | login |
| 0 | exit (temiz cikis) |

---

## 6. Onemli Kurallar

1. **Is mantigi hic degismiyor.** Validasyon, hesap islemleri, ucretler, limitler, dosya formati — hepsi ayni.
2. **Hata mesajlari degismiyor.** `ERROR [...]` ve `OK:` formati korunur.
3. **Parametre prompt'lari degismiyor.** `Enter account number:`, `Enter amount:` vb. aynen kalir.
4. **CSV dosya formati degismiyor.** `accounts.csv` ve `transactions.csv` ayni.
5. **Birim testler cogunlukla degismiyor.** Sadece `parse_command` birim testleri etkilenir.
6. **Geriye uyumluluk (opsiyonel):** `parse_command` hem numara hem isim kabul edebilir. Boylece eski stdin dosyalari da (menusuz) calismaya devam eder.
7. **Mutantlar tekrar calistirilmali.** Mutant patch'leri is mantigi koduna uygulanir, menu'yu etkilemez, ama sistem testleri degistigi icin sonuclarin tutarliligini dogrulamak sart.

---

## 7. Risk ve Dikkat Edilecekler

| Risk | Etki | Onlem |
|------|------|-------|
| Sistem testlerinde beklenen cikti uyumsuzlugu | Testler kirilir | Her test dosyasi icin once 1 testi duzelt, calistir, dogrula, sonra gerisini yap |
| Menu satir sayisi hesabi | Fuzz runner'da satir karsilastirmasi bozulur | Menu satirlarini ciktidan cikaran bir `strip_menu()` yardimci fonksiyonu yaz |
| EOF davranisi menu prompt'unda | Beklenmeyen cikis kodu | EOF'u menu prompt'unda da test et |
| Regresyon branch'i uyumsuzlugu | Branch testleri kirilir | Regresyon branch'ine de menu degisikligini uygula |
| Savunmada hoca eski formati sorarsa | Puan kaybi | "proje4.pdf menu'yu yasaklamiyor, [C] convention'di" diye acikla |

---

## 8. Calisma Sirasi

- [x] 1. [Kisi 1] main.c'yi degistir, derle, mevcut birim testlerin gectigini dogrula
- [x] 2. [Kisi 2] parse_command'a numara destegi (gereksiz bulundu, bkz. 2.1/2.2 notlari; yerine test_menu_navigation.py yazildi, 12/12 gecti)
- [x] 3. [Kisi 1] test_deposit_cli.py guncelle + calistir (13/13 gecti)
- [x] 4. [Kisi 3] test_monetary_commands.py guncelle + calistir (3 ve 4 paralel; 18/18 gecti)
- [x] 5. [Kisi 2] fuzz_runner.py guncelle + calistir (150 senaryo, 0 hata)
- [x] 6. [Kisi 2] mutant testlerini tekrar calistir (9/9 killed, %100)
- [x] 7. [Kisi 3] regresyon branch'inde test (43/43 sistem testi, 16/16 birim test programi gecti)
- [x] 8. [Hep birlikte] temiz kopyadan derle + tum testler + son kontrol (tamamlandi: 0 uyari, 705+ birim, 31 sistem, 150 fuzz, 9/9 mutant, proje4 $4.3 dogrulandi)

**Hedef:** 28 Aralik aksami her sey tamamlanmis ve son entegrasyon testi yapilmis olmali.
