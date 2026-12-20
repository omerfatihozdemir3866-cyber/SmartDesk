# Güvenlik

Bu depo herkese açıktır. Aşağıdaki bilgiler **depoya asla girmez**:

| Bilgi | Nerede durur |
|---|---|
| Wi-Fi adı ve şifresi | SD karttaki `wifi.txt`, yedek olarak `SmartDesk/gizli.h` (ikisi de `.gitignore`'da) |
| Firebase adresi | `SmartDesk/gizli.h`, `SmartDeskApp/local.properties`, GitHub Secrets'ta `FIREBASE_URL` |
| APK imza anahtarı | Bilgisayarda `%USERPROFILE%\.android\debug.keystore`, GitHub Secrets'ta `DEBUG_KEYSTORE_B64` |
| Derlenmiş `SmartDesk.bin` ve APK | GitHub Actions çıktısı, `CIKTI_SIFRE` ile şifreli zip |

Örnek dosyalar: `SmartDesk/gizli.h.ornek`, `SD_Kart_Icerigi/wifi.txt.ornek`.

## Kurallar
- Şifre, anahtar ya da adres içeren bir dosyayı commit etmeden önce `git status` ile kontrol et.
- GitHub'ın **Push protection** özelliği açıktır; bilinen türde bir sır gönderilmeye çalışılırsa engellenir.
- Bir sır yanlışlıkla depoya girerse: önce sırrı değiştir (Wi-Fi şifresi, imza anahtarı vb.),
  sonra depodan kaldır. Commit geçmişinde kalan sır silinmiş sayılmaz.

## Güvenlik açığı bildirme
Bir sorun fark edersen herkese açık bir "issue" açma; proje sahibine doğrudan haber ver.
