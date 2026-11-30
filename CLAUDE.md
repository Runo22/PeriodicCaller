# Kurallar

- Kullanıcıyla Türkçe konuş; kod, yorum ve commit mesajları İngilizce.
- Header'larda include guard değil `#pragma once`.
- İsimlendirme: fonksiyon ve değişkenler `snake_case`, private üyeler `_member`, sınıf/tip adları `PascalCase`.
- Include düzeni Runo22/stash reposundaki pre-commit hook'una uymalı:
  `python <stash>/cpp-include-sorter/sort_includes.py --check <dosyalar>` (düzeltmek için `--check`'siz).
  Değiştirdiğin her `.cpp/.hpp` için commit'ten önce çalıştır. Kısaca: `.cpp`'nin kendi header'ı en üstte,
  sonra `// Standard Headers`, `// Windows Headers`, ... bölümleri `////` ayırıcılarla; `#undef` gibi kodlar
  include bloğunun altına.
- Yalnızca MSVC (VS 2022 17.2+ / 2026), C++23. Değişiklikleri `/W4 /WX` temiz tut; doğrulama GitHub CI'da.
