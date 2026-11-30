# Kaynak dosyaları kendi CMake projenize eklemek

Bu belge, PeriodicCaller'ı ayrı bir kütüphane olarak (`add_subdirectory`) değil, **iki dosyasını kendi projenize
kopyalayarak** kullanmak içindir; örneğin bir `util` kütüphanesinin içine koymak.

> En az uğraştıran yol hâlâ tüm repoyu `add_subdirectory(PeriodicCaller)` ile eklemektir (README → *Derleme*).
> Dosyaları kopyalamak, projenizin kendi hedeflerine gömmek istediğinizde mantıklıdır.

## 1. Kopyalanacak dosyalar

Yalnızca iki dosya gerekir; başka bağımlılık, `.lib` veya DLL yoktur:

| Repo'daki yol | Ne |
|---|---|
| `include/periodic_caller/PeriodicCaller.hpp` | Public header |
| `src/PeriodicCaller.cpp` | Implementasyon |

`.cpp` dosyası header'ı `#include "periodic_caller/PeriodicCaller.hpp"` ile ister. En kolayı bu klasör yapısını korumaktır:

```text
src/util/
├── CMakeLists.txt
├── periodic_caller/
│   └── PeriodicCaller.hpp
└── PeriodicCaller.cpp
```

Dosya adlarını değiştirirseniz (örn. `periodic_caller.cpp`, `periodic_caller.hpp`) `.cpp`'nin ilk satırındaki
`#include`'u da yeni ada göre düzeltin.

**Güncellerken iki dosyayı her zaman birlikte değiştirin.** Farklı sürümlerden header ve `.cpp` birlikte derlenmez
ya da daha kötüsü derlenip yanlış çalışır.

## 2. Gereksinimler

- **MSVC**: Visual Studio 2022 17.2+ veya Visual Studio 2026. Windows SDK dışında hiçbir şey linklenmez
  (`winmm.lib` gerekmez; eski Windows için gereken fonksiyonlar çalışma anında yüklenir).
- **C++23** (`std::move_only_function`). MSVC'de bu `/std:c++latest` demektir; CMake'te `cxx_std_23` bunu verir.
  Bu ayar `.cpp`'yi derleyen hedefe **ve header'ı include eden her hedefe** gerekir (bu yüzden aşağıda `PUBLIC`).
- Kaynak dosyalar yalnızca ASCII içerir; `/utf-8` gerekmez. `/W4 /permissive-` ile uyarısız derlenir
  (CI'da `/WX` ile kontrol ediliyor).

## 3. CMake

### A) Statik kütüphane veya exe içine

`util` statik bir kütüphaneyse (veya doğrudan exe'nize ekliyorsanız) ek tanım gerekmez:

```cmake
# src/util/CMakeLists.txt
target_sources(resim_util PRIVATE PeriodicCaller.cpp)

# "periodic_caller/PeriodicCaller.hpp" bu klasörün altında. PUBLIC: util'i kullananlar da include edebilsin.
target_include_directories(resim_util PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Header C++23 istiyor; util'i linkleyen her hedefe de geçsin.
target_compile_features(resim_util PUBLIC cxx_std_23)
```

> Statik kütüphanede **her modül (exe, her DLL) kendi kopyasını** taşır; `PeriodicCaller::shared()` modül başına
> ayrı bir instance olur. Plugin'ler arasında tek ortak zamanlayıcı istiyorsanız (B)'yi kullanın.

### B) DLL içine (plugin'lerle ortak zamanlayıcı)

`util` bir DLL ise (`add_library(resim_util SHARED ...)`), yukarıdakilere ek olarak:

```cmake
target_compile_definitions(resim_util
    PRIVATE   PERIODIC_CALLER_EXPORTS     # util DLL derlenirken: __declspec(dllexport)
    INTERFACE PERIODIC_CALLER_IMPORTS)    # util'i linkleyen exe/plugin'ler: __declspec(dllimport)
```

`PRIVATE`/`INTERFACE` ayrımı önemlidir: DLL'in kendisi *export*, onu kullananlar *import* etmelidir; ikisi aynı
anda tanımlanmamalıdır. `target_link_libraries(my_plugin PRIVATE resim_util)` diyen her hedef `IMPORTS`'u otomatik alır.
CMake dışında derlenen bir modül header'ı include ediyorsa `PERIODIC_CALLER_IMPORTS`'u kendisi tanımlamalıdır.

Projenizin zaten bir export makrosu varsa (örn. `generate_export_header` ile üretilmiş `RESIM_UTIL_EXPORT`), onun
yerine şunu da kullanabilirsiniz; header `PERIODIC_CALLER_API` önceden tanımlıysa ona dokunmaz:

```cmake
target_compile_definitions(resim_util PUBLIC "PERIODIC_CALLER_API=RESIM_UTIL_EXPORT")
# ve RESIM_UTIL_EXPORT'u tanımlayan header'ın PeriodicCaller.hpp'den ÖNCE include edildiğinden emin olun.
```

Bu iş genelde daha karışıktır; `EXPORTS`/`IMPORTS` ikilisi önerilir.

### C) Projede açıksa: unity build ve precompiled header

- **Unity build** (`CMAKE_UNITY_BUILD` / `UNITY_BUILD`): `.cpp` içinde anonim namespace'te `UniqueHandle`,
  `load_function`, `widen` gibi genel isimler var; başka dosyalarla aynı birleşik dosyaya düşerse çakışabilir.
  Bu dosyayı unity build'den çıkarın:

  ```cmake
  set_source_files_properties(PeriodicCaller.cpp PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)
  ```

- **Precompiled header** `<windows.h>`'ı `NOMINMAX` olmadan içeriyorsa sorun yok: header ve `.cpp` `min`/`max`
  makrolarına karşı korumalıdır (CI'da `tests/windows_macros_test.cpp` ile test ediliyor). Yine de PCH ile ilgili bir
  hata görürseniz `SKIP_PRECOMPILE_HEADERS ON` özelliğini bu dosyaya verin.

- **Qt (AUTOMOC/AUTOUIC)**: Header'da `Q_OBJECT` yok, moc'un yapacağı bir şey yok; ayar gerekmez.

## 4. Kullanım

### Exe / host

```cpp
#include <periodic_caller/PeriodicCaller.hpp>
using namespace std::chrono_literals;
namespace pc = periodic_caller;

int main() {
    auto& caller = pc::PeriodicCaller::shared();        // (B) senaryosunda tüm modüllerde aynı nesne
    const auto id = caller.add(5ms, [] { /* ... */ }, {.name = "control"});
    // ...
    caller.remove_and_wait(id);
}   // süreç kapanırken shared() için bir şey yapmanız gerekmez
```

Görevler kendi thread'lerinde çalışır. Qt widget'larına dokunmak için README → *Qt ile* bölümüne bakın.

### Plugin DLL

```cpp
#include <periodic_caller/PeriodicCaller.hpp>
#include <utility>
namespace pc = periodic_caller;
using namespace std::chrono_literals;

namespace {
pc::TaskScope* g_scope = nullptr;   // Global NESNE değil, pointer: destructor'ı DllMain'de çalışmasın
}

extern "C" __declspec(dllexport) void plugin_start() {
    g_scope = new pc::TaskScope();                       // PeriodicCaller::shared() kullanır
    g_scope->add(pc::hz(60), [] { /* ... */ }, {.name = "my_plugin.render"});
}

extern "C" __declspec(dllexport) void plugin_stop() {
    delete std::exchange(g_scope, nullptr);              // görevleri kaldırır, çalışanların bitmesini BEKLER
}
```

Host sırası: `plugin_stop()` → `FreeLibrary(plugin)`. Kuralların gerekçeleri README → *Birden fazla DLL (plugin) ile
kullanım* bölümünde.

## 5. Sık karşılaşılan hatalar

| Belirti | Sebep / çözüm |
|---|---|
| `#error "PeriodicCaller requires C++23 std::move_only_function..."` | Header'ı include eden hedef C++23 ile derlenmiyor. `target_compile_features(... PUBLIC cxx_std_23)` o hedefe ulaşıyor mu bakın; VS 2022 17.2'den eski sürümler desteklenmez. |
| `mmsyscom.h(94): error C2146 ...`, `C3646 'ms': unknown override specifier` | `.cpp`'nin eski bir sürümü (`<timeapi.h>` include ediyordu). Güncel `src/PeriodicCaller.cpp`'yi alın. |
| `C2589: '(' : illegal token on right side of '::'` veya `max` makrosu hataları | Eski sürüm + `NOMINMAX`'sız `<windows.h>`. Güncel iki dosyayı alın (ya da projede `NOMINMAX` tanımlayın). |
| `LNK2019: unresolved external symbol ... periodic_caller::PeriodicCaller::...` | `.cpp` hiçbir hedefe eklenmemiş ya da plugin `resim_util`'i linklemiyor. |
| Plugin'ler farklı `shared()` instance'ları görüyor | `.cpp` birden fazla modüle derlenmiş (her biri kendi kopyasını alır) veya kütüphane statik. `.cpp`'yi **tek bir DLL**'e koyun, (B)'yi uygulayın. |
| `C4251` uyarıları | Header bunu zaten bastırıyor; görüyorsanız header'ın eski bir kopyası kullanılıyor olabilir. Aynı derleyici ve `/MD` ile zararsızdır. |
| `FreeLibrary` sonrası çökme | Plugin unload'dan önce görevlerini kaldırmadı. `plugin_stop()` içinde `TaskScope`'u silin / `remove_and_wait()` çağırın. |
| Kapanışta / `FreeLibrary` sırasında donma | `TaskScope` veya `PeriodicCaller` global/statik bir nesne; destructor'ı DllMain'de (loader lock) thread bekliyor. Pointer kullanıp kendi kapanış fonksiyonunuzda silin. |
| `/MT` ile derlenmiş bir modülde rastgele çökme | Tüm modüller aynı VS sürümü ve `/MD` ile derlenmelidir (API'de STL tipleri var). |

## 6. Kontrol listesi

- [ ] `PeriodicCaller.hpp` ve `PeriodicCaller.cpp` aynı sürümden, birlikte kopyalandı.
- [ ] `.cpp` yalnızca **bir** hedefe eklendi (DLL senaryosunda: util DLL).
- [ ] Header'ı include eden her hedef `cxx_std_23` alıyor.
- [ ] DLL ise: `PRIVATE PERIODIC_CALLER_EXPORTS` + `INTERFACE PERIODIC_CALLER_IMPORTS`.
- [ ] Unity build açıksa dosya hariç tutuldu.
- [ ] Plugin'ler görevlerini `TaskScope` ile ekleyip `plugin_stop()` içinde temizliyor; host `FreeLibrary`'den önce `plugin_stop()` çağırıyor.
