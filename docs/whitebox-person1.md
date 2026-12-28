# Kişi 1 — Beyaz Kutu Analizi (Döngü Kapsamı ve `parse_amount` CFG Analizi)

Bu belge, Kişi 1'in sorumlu olduğu `src/file_io.c` (`read_accounts`) ve `src/validation.c` (`parse_amount`) fonksiyonları için döngü kapsamı analizi ile `parse_amount` fonksiyonunun kontrol akış grafiği (CFG), temel blok, McCabe karmaşıklığı ve bağımsız yol analizini içerir.

---

## 1. Döngü Kapsamı Analizi

### 1.1 `read_accounts` Kayıt Okuma Döngüsü (`src/file_io.c:164-174`)

```c
while ((result = read_record(file, line, sizeof line)) == RECORD_OK) {
    Account account;

    if (!parse_account(line, &account) || account_exists(state, account.id)) {
        return ERR_FILE_CORRUPT;
    }
    if (state->account_count == MAX_ACCOUNTS) {
        return ERR_CAPACITY_EXCEEDED;
    }
    state->accounts[state->account_count++] = account;
}
```

| Yineleme Durumu | Girdi / Fixture | Test Fonksiyonu (Test ID) | Beklenen Sonuç |
| --- | --- | --- | --- |
| **0 yineleme** | `tests/fixtures/accounts_empty.csv` (yalnızca başlık satırı) | `test_load_empty_zero_records` (`tests/unit/test_file_io.c:112`) | `BANK_OK`, `account_count = 0` |
| **1 yineleme** | `tests/fixtures/accounts_one.csv` (başlık + 1 hesap: `00001`) | `test_load_one_record` (`tests/unit/test_file_io.c:123`) | `BANK_OK`, `account_count = 1` |
| **2 yineleme** | `tests/fixtures/accounts_two.csv` (başlık + 2 hesap: `00001`, `00002`) | `test_load_two_records` (`tests/unit/test_file_io.c:140`) | `BANK_OK`, `account_count = 2` |
| **Çok yineleme (6)** | `tests/fixtures/accounts_many.csv` (başlık + 6 hesap, UTF-8 isimli `00010` dahil) | `test_load_many_records_with_utf8` (`tests/unit/test_file_io.c:164`) | `BANK_OK`, `account_count = 6` |
| **Döngü içi erken çıkış (bozuk/yinelenen)** | `accounts_bad_id.csv`, `accounts_bad_utf8.csv`, `accounts_duplicate_id.csv` vb. | `test_load_corrupt_files` (`tests/unit/test_file_io.c:92`) | `ERR_FILE_CORRUPT`, `account_count = 0`, dosya değişmez |
| **Döngü içi erken çıkış (kapasite)** | 1025 hesaplı dosya (`MAX_ACCOUNTS` = 1024) | TC-RV-08, `test_load_capacity` (`tests/unit/test_review_person1.c`) | `ERR_CAPACITY_EXCEEDED`, `account_count = 0` |

### 1.2 `parse_amount` Karakter Okuma Döngüleri (`src/validation.c:108-129`)

`parse_amount` içinde iki `while` döngüsü vardır:

#### A. Tam Sayı (Lira) Basamak Döngüsü (`src/validation.c:108-118`)

```c
while (*p >= '0' && *p <= '9') {
    int digit = *p - '0';
    if (!overflow) {
        if (lira > (INT64_MAX - digit) / 10) {
            overflow = true;
        } else {
            lira = lira * 10 + digit;
        }
    }
    p++;
}
```

| Yineleme Durumu | Örnek Girdi | Test Fonksiyonu (Test ID) | Not / Gerekçe |
| --- | --- | --- | --- |
| **0 yineleme** | — | — | **Mümkün değil (yürütülemez).** `src/validation.c:103` satırındaki `if (text == NULL \|\| text[0] < '0' \|\| text[0] > '9') return false;` kontrolü nedeniyle döngüye ulaşan her girdi rakamla başlar; `p = text` olduğundan ilk koşul daima doğrudur. |
| **1 yineleme** | `"5"`, `"0"` | `test_parse_amount_overflow_and_loops` (`tests/unit/test_validation.c:172`), `test_parse_amount_zero_rules` (`tests/unit/test_validation.c:117`) | `"5"` -> `500` kuruş; `"0"` (`allow_zero=true`) -> `0` kuruş |
| **2 yineleme** | `"12"`, `"10"` | `test_parse_amount_overflow_and_loops` (`tests/unit/test_validation.c:176`), `test_parse_amount_command_valid` (`tests/unit/test_validation.c:91`) | `"12"` -> `1200` kuruş; `"10"` -> `1000` kuruş |
| **Çok yineleme (6 / 20)** | `"123456.78"`, `"99999999999999999999.99"` | `test_parse_amount_overflow_and_loops` (`tests/unit/test_validation.c:165, 180`) | `"123456.78"` 6 lira basamağı; taşma girdisi 20 lira basamağı işler |

#### B. Ondalık (Kuruş) Basamak Döngüsü (`src/validation.c:122-129`)

```c
while (*p >= '0' && *p <= '9') {
    frac_digits++;
    if (frac_digits > 2) {
        return false;
    }
    kurus = kurus * 10 + (*p - '0');
    p++;
}
```

| Yineleme Durumu | Örnek Girdi | Test Fonksiyonu (Test ID) | Beklenen Sonuç |
| --- | --- | --- | --- |
| **0 yineleme** | `"10."` | `test_parse_amount_invalid_format` (`tests/unit/test_validation.c:138`) | `frac_digits == 0` dalından `false` |
| **1 yineleme** | `"10.5"` | `test_parse_amount_command_valid` (`tests/unit/test_validation.c:95`) | `frac_digits == 1` dalında `kurus *= 10` -> `1050` |
| **2 yineleme** | `"10.50"`, `"123456.78"` | `test_parse_amount_command_valid` (`tests/unit/test_validation.c:99`), `test_parse_amount_overflow_and_loops` (`tests/unit/test_validation.c:180`) | `true`, sırasıyla `1050` ve `12345678` |
| **3. yinelemede çıkış** | `"10.555"` | `test_parse_amount_invalid_format` (`tests/unit/test_validation.c:137`) | `frac_digits > 2` doğru olur, `false` döner |

---

## 2. `parse_amount` Kontrol Akış Grafiği (CFG)

Kaynak: `src/validation.c:92-161`

```mermaid
flowchart TD
    N1["N1 (92-100): init; out_overflow != NULL?"]
    N2["N2 (101): *out_overflow = false"]
    N3["N3 (103): text == NULL or text[0] not digit?"]
    N4["N4 (104): return false"]
    N5["N5 (107): p = text"]
    N6["N6 (108): *p is digit? (lira while)"]
    N7["N7 (109-110): digit = *p-'0'; !overflow?"]
    N8["N8 (111): lira > (INT64_MAX - digit) / 10?"]
    N9["N9 (112): overflow = true"]
    N10["N10 (114): lira = lira * 10 + digit"]
    N11["N11 (117): p++"]
    N12["N12 (120): *p == '.'?"]
    N13["N13 (121): p++"]
    N14["N14 (122): *p is digit? (kurus while)"]
    N15["N15 (123-124): frac_digits++; frac_digits > 2?"]
    N16["N16 (125): return false"]
    N17["N17 (127-128): kurus = kurus*10 + digit; p++"]
    N18["N18 (130): frac_digits == 0?"]
    N19["N19 (131): return false"]
    N20["N20 (133): frac_digits == 1?"]
    N21["N21 (134): kurus *= 10"]
    N22["N22 (138): *p != NUL?"]
    N23["N23 (139): return false"]
    N24["N24 (142): !overflow?"]
    N25["N25 (143): lira > (INT64_MAX - kurus) / 100?"]
    N26["N26 (144): overflow = true"]
    N27["N27 (146): total = lira * 100 + kurus"]
    N28["N28 (150): !allow_zero && !overflow && total == 0?"]
    N29["N29 (151): return false"]
    N30["N30 (154): out_overflow != NULL?"]
    N31["N31 (155): *out_overflow = overflow"]
    N32["N32 (157): !overflow && out_kurus != NULL?"]
    N33["N33 (158): *out_kurus = total"]
    N34["N34 (160): return true"]
    EXIT(["EXIT"])

    N1 -->|T| N2
    N1 -->|F| N3
    N2 --> N3
    N3 -->|T| N4
    N3 -->|F| N5
    N4 --> EXIT
    N5 --> N6
    N6 -->|T| N7
    N6 -->|F| N12
    N7 -->|T| N8
    N7 -->|F| N11
    N8 -->|T| N9
    N8 -->|F| N10
    N9 --> N11
    N10 --> N11
    N11 --> N6
    N12 -->|T| N13
    N12 -->|F| N22
    N13 --> N14
    N14 -->|T| N15
    N14 -->|F| N18
    N15 -->|T| N16
    N15 -->|F| N17
    N16 --> EXIT
    N17 --> N14
    N18 -->|T| N19
    N18 -->|F| N20
    N19 --> EXIT
    N20 -->|T| N21
    N20 -->|F| N22
    N21 --> N22
    N22 -->|T| N23
    N22 -->|F| N24
    N23 --> EXIT
    N24 -->|T| N25
    N24 -->|F| N28
    N25 -->|T| N26
    N25 -->|F| N27
    N26 --> N28
    N27 --> N28
    N28 -->|T| N29
    N28 -->|F| N30
    N29 --> EXIT
    N30 -->|T| N31
    N30 -->|F| N32
    N31 --> N32
    N32 -->|T| N33
    N32 -->|F| N34
    N33 --> N34
    N34 --> EXIT
```

### McCabe Döngüsel Karmaşıklığı

- **Düğüm sayısı (`N`):** `35` (`N1..N34` + `EXIT`)
- **Kenar sayısı (`E`):** `50`
- **Karar (predicate) düğümü sayısı (`P`):** `16` (`N1, N3, N6, N7, N8, N12, N14, N15, N18, N20, N22, N24, N25, N28, N30, N32`)
- **Karmaşıklık:** `V(G) = E - N + 2 = 50 - 35 + 2 = 17` (`P + 1 = 16 + 1 = 17`)

---

## 3. Temel Bloklar ve Test Eşlemesi

| Blok | CFG Düğümleri | Satır Aralığı | Ziyaret Eden Test / Girdi |
| --- | --- | --- | --- |
| **B1** | `N1` | 92–100 | Tüm `parse_amount` testleri |
| **B2** | `N2` | 101 | Tüm `parse_amount` testleri (`&overflow` verilir) |
| **B3** | `N3` | 103 | Tüm `parse_amount` testleri |
| **B4** | `N4` | 104 | `test_parse_amount_invalid_format` (`".50"`, `"-5"`, `"+5"`, `"abc"`, `" 10"`, `""`) |
| **B5** | `N5` | 107 | `test_parse_amount_command_valid` (`"10"`) |
| **B6** | `N6` | 108 | `test_parse_amount_command_valid` (`"10"`) |
| **B7** | `N7` | 109–110 | `test_parse_amount_command_valid` (`"10"`), `test_parse_amount_overflow_and_loops` (`"99999999999999999999.99"`) |
| **B8** | `N8` | 111 | `test_parse_amount_command_valid` (`"10"`) |
| **B9** | `N9` | 112 | `test_parse_amount_overflow_and_loops` (`"99999999999999999999.99"`) |
| **B10** | `N10` | 114 | `test_parse_amount_command_valid` (`"10"`) |
| **B11** | `N11` | 117 | `test_parse_amount_command_valid` (`"10"`) |
| **B12** | `N12` | 120 | `test_parse_amount_command_valid` (`"10"`, `"10.50"`) |
| **B13** | `N13` | 121 | `test_parse_amount_command_valid` (`"10.50"`) |
| **B14** | `N14` | 122 | `test_parse_amount_command_valid` (`"10.50"`), `test_parse_amount_invalid_format` (`"10."`) |
| **B15** | `N15` | 123–124 | `test_parse_amount_command_valid` (`"10.50"`), `test_parse_amount_invalid_format` (`"10.555"`) |
| **B16** | `N16` | 125 | `test_parse_amount_invalid_format` (`"10.555"`) |
| **B17** | `N17` | 127–128 | `test_parse_amount_command_valid` (`"10.50"`) |
| **B18** | `N18` | 130 | `test_parse_amount_invalid_format` (`"10."`), `test_parse_amount_command_valid` (`"10.50"`) |
| **B19** | `N19` | 131 | `test_parse_amount_invalid_format` (`"10."`) |
| **B20** | `N20` | 133 | `test_parse_amount_command_valid` (`"10.5"`, `"10.50"`) |
| **B21** | `N21` | 134 | `test_parse_amount_command_valid` (`"10.5"`) |
| **B22** | `N22` | 138 | `test_parse_amount_command_valid` (`"10"`), `test_parse_amount_invalid_format` (`"10,50"`, `"10 "`, `"1e3"`) |
| **B23** | `N23` | 139 | `test_parse_amount_invalid_format` (`"10,50"`, `"10 "`, `"1e3"`) |
| **B24** | `N24` | 142 | `test_parse_amount_command_valid` (`"10"`), `test_parse_amount_overflow_and_loops` (`"99999999999999999999.99"`) |
| **B25** | `N25` | 143 | `test_parse_amount_command_valid` (`"10"`) |
| **B26** | `N26` | 144 | `test_parse_amount_cfg_extra_paths` (`"92233720368547758.08"`) |
| **B27** | `N27` | 146 | `test_parse_amount_command_valid` (`"10"`) |
| **B28** | `N28` | 150 | `test_parse_amount_zero_rules` (`"0"`), `test_parse_amount_command_valid` (`"10"`) |
| **B29** | `N29` | 151 | `test_parse_amount_zero_rules` (`"0"`, `"0.0"`, `"0.00"` with `allow_zero=false`) |
| **B30** | `N30` | 154 | `test_parse_amount_command_valid` (`"10"`) |
| **B31** | `N31` | 155 | `test_parse_amount_command_valid` (`"10"`) |
| **B32** | `N32` | 157 | `test_parse_amount_command_valid` (`"10"`), `test_parse_amount_overflow_and_loops` (`"99999999999999999999.99"`) |
| **B33** | `N33` | 158 | `test_parse_amount_command_valid` (`"10"`) |
| **B34** | `N34` | 160 | `test_parse_amount_command_valid` (`"10"`) |

---

## 4. Bağımsız Yollar (`V(G) = 17`)

Her satır bir önceki yollara göre en az bir yeni kenar veya karar dalı ekler:

| Yol | Karar / İz Özeti | Durum | Test ID / Gerekçe |
| --- | --- | --- | --- |
| **P1** | `N1(T)->N2->N3(F)->N5->N6(T)->N7(T)->N8(F)->N10->N11->N6(F)->N12(F)->N22(F)->N24(T)->N25(F)->N27->N28(F)->N30(T)->N31->N32(T)->N33->N34->EXIT` | Yürütülebilir (Kapsandı) | `test_parse_amount_command_valid` (`"10"`, `allow_zero=false`) |
| **P2** | `N1(F)->N3(F)->...->N28(F)->N30(F)->N32(T)->N33->N34->EXIT` | Yürütülebilir (Kapsandı) | `test_parse_amount_cfg_extra_paths` (`"10"`, `out_overflow = NULL`) |
| **P3** | `N1(T)->N2->N3(T)->N4->EXIT` | Yürütülebilir (Kapsandı) | `test_parse_amount_invalid_format` (`".50"`, `""`, `"-5"`, `"abc"`) |
| **P4** | `N1(T)->N2->N3(F)->N5->N6(F)->...` | **Yürütülemez** | `N3`, `text[0]` karakterinin ASCII rakam olduğunu garanti eder; `N6` girişte `F` olamaz |
| **P5** | `P1` ile aynı, ancak `N8(T)->N9->N11`, sonraki basamakta `N7(F)->N11`, ardından `N24(F)->N28(F)->N30(T)->N31->N32(F)->N34->EXIT` | Yürütülebilir (Kapsandı) | `test_parse_amount_overflow_and_loops` (`"99999999999999999999.99"`) |
| **P6** | `N8(T)->N9->N11->N6(F)->N12(F)->N22(F)->N24(F)->...->N32(F)->N34->EXIT` | Yürütülebilir (Kapsandı) | `test_parse_amount_cfg_extra_paths` (`"9999999999999999999"`, son lira basamağında taşma; `N7(F)` dalına tekrar girilmez) |
| **P7** | `P1` ile aynı, ancak `N12(T)->N13->N14(T)->N15(F)->N17->N14(T)->N15(F)->N17->N14(F)->N18(F)->N20(F)->N22(F)` | Yürütülebilir (Kapsandı) | `test_parse_amount_command_valid` (`"10.50"`) |
| **P8** | `P7` ile aynı, ancak 3. ondalık basamakta `N15(T)->N16->EXIT` | Yürütülebilir (Kapsandı) | `test_parse_amount_invalid_format` (`"10.555"`) |
| **P9** | `P1` ile aynı, ancak `N12(T)->N13->N14(F)->N18(T)->N19->EXIT` | Yürütülebilir (Kapsandı) | `test_parse_amount_invalid_format` (`"10."`) |
| **P10** | `P1` ile aynı, ancak `N12(T)->N13->N14(T)->N15(F)->N17->N14(F)->N18(F)->N20(T)->N21->N22(F)` | Yürütülebilir (Kapsandı) | `test_parse_amount_command_valid` (`"10.5"`) |
| **P11** | `P1` ile aynı, ancak `N22(T)->N23->EXIT` | Yürütülebilir (Kapsandı) | `test_parse_amount_invalid_format` (`"10,50"`, `"10 "`, `"1e3"`) |
| **P12** | `P1` ile aynı, ancak `N25(T)->N26->N28(F)->N30(T)->N31->N32(F)->N34->EXIT` | Yürütülebilir (Kapsandı) | `test_parse_amount_cfg_extra_paths` (`"92233720368547758.08"`, `lira * 100 + kurus` taşması) |
| **P13** | `P1` ile aynı, ancak `N28(T)->N29->EXIT` | Yürütülebilir (Kapsandı) | `test_parse_amount_zero_rules` (`"0"`, `allow_zero=false`) |
| **P14** | `N1(T)->...->N30(F)` | **Yürütülemez** | `out_overflow` işaretçisi fonksiyon içinde değiştirilmez; `N1` ve `N30` farklı dallar alamaz |
| **P15** | `N7(F)->...->N24(T)` | **Yürütülemez** | `overflow` bayrağı tek yönlüdür (`false -> true`), hiçbir yerde `false` yapılmaz |
| **P16** | `N12(T)->N13->N14(F)->N18(F)` | **Yürütülemez** | `N14` hiç çalışmazsa `frac_digits` değeri `0` kalır; `N18` yanlış olamaz |
| **P17** | `P1` ile aynı, ancak `N32(F)->N34->EXIT` (`overflow == false` ve `out_kurus == NULL`) | Yürütülebilir (Kapsandı) | `test_parse_amount_cfg_extra_paths` (`"10"`, `out_kurus = NULL`) |

### Özet

- `parse_amount` için toplam `34` temel bloğun tamamı (**`34/34` — %100**) ziyaret edilmektedir.
- Toplam `17` bağımsız yoldan **`13` tanesi yürütülebilir**, **`4` tanesi (`P4`, `P14`, `P15`, `P16`) yapısal olarak yürütülemez**.
- Yürütülebilir `13` yolun tamamı (**`13/13` — %100**) `tests/unit/test_validation.c` testleriyle doğrudan kapsanmaktadır (`P1`, `P2`, `P3`, `P5`, `P6`, `P7`, `P8`, `P9`, `P10`, `P11`, `P12`, `P13`, `P17`).

---

## 5. Test Seçimi, Bitiş Ölçütü ve Boşluklar

**Testler nasıl seçildi.** `test_validation.c` ve `test_file_io.c` testleri önce şartnameden (`GR-01`, `GR-02`, `FS-01`) eşdeğer bölümler ve sınır değerlerle yazıldı. Ardından kod incelenerek eksik kalan durumlar arandı:

- **Döngü:** Her döngü için 0, 1, 2 ve çok yineleme yaptıran girdiler belirlendi. `read_accounts` için dört fixture (`accounts_empty`, `accounts_one`, `accounts_two`, `accounts_many`), `parse_amount` için farklı basamak sayıları kullanıldı.
- **Temel blok ve yol:** Mevcut testler CFG üzerindeki yollarla eşleştirildi. Yürütülebilir olduğu hâlde testi olmayan dört yol (`P2`, `P6`, `P12`, `P17`) için `test_parse_amount_cfg_extra_paths` eklendi (`d6b1d67`).

| Teknik | Bitiş ölçütü | Ulaşılan | Boşluk |
| --- | --- | --- | --- |
| Döngü | Her döngü, mümkün olduğu yerde 0, 1, 2 ve çok kez yinelenir | `read_accounts`: 0, 1, 2, 6. Lira döngüsü: 1, 2, 6, 20. Kuruş döngüsü: 0, 1, 2 ve üçüncü basamakta çıkış | Lira döngüsünde 0 yineleme yürütülemez; kuruş döngüsü ikiden fazla basamağı kabul etmez |
| Temel blok | Her blok en az bir testte ziyaret edilir | `34/34` | Yok |
| Yol | Yürütülebilir her bağımsız yol bir teste bağlanır, yürütülemeyenler açıklanır | `13/13` | `P4`, `P14`, `P15`, `P16` yürütülemez |

Yol kapsamı, seçilen 17 bağımsız yolu kapsar; döngüler nedeniyle olası bütün yolları kapsamaz.
