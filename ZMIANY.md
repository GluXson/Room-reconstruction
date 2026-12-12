# Room Reconstruction: lista zmian

## 1. Wszystko z trójkątów
- Cała geometria jest rysowana jako `GL_TRIANGLES`. W projekcie nie ma już `GL_QUADS`, `GL_QUAD_STRIP` ani `GL_TRIANGLE_FAN`. Dotyczy to też panelu pomocy (UIManager).
- Nowy moduł `src/core/Geometry.h/.cpp` (przestrzeń nazw `geo`) zawiera prymitywy zbudowane z trójkątów: `rect`, `gridPlane`, `box`, `cylinder`, `frustum`, `disc`, `annulus`, `sphere`, `lathe` (bryła obrotowa), `tube` (rurka po krzywej) i `parametric` (powierzchnia parametryczna).
- `geo::triangle()` sam ustawia kolejność wierzchołków (CCW względem normalnej). Dzięki temu dwustronne oświetlenie działa poprawnie na każdej ściance.

## 2. Zagęszczenie siatki i światło
- Stały potok OpenGL liczy oświetlenie tylko w wierzchołkach (cieniowanie Gourauda). Dlatego każda powierzchnia jest dzielona na trójkąty o boku do **5 cm** (`geo::gridStep`). Scena ma ok. 195 tys. trójkątów.
- Ściany to jedna siatka z wyciętymi otworami. Linie siatki są wspólne dla sąsiednich ścian, więc na łączeniach nie ma szczelin.
- Geometria statyczna jest kompilowana raz do display list (`geo::CachedList`), więc gęsta siatka nie spowalnia rysowania.
- Naprawione światła:
  - lampy miały zerowe światło rozproszone (`GL_DIFFUSE = 0`) i świeciły tylko odblaskiem;
  - pozycje świateł były ustawiane w połowie klatki, więc podłoga i ściany dostawały pozycję z poprzedniej klatki. Teraz ustawia je `Room::applyLights()` zaraz po kamerze;
  - doszło trzecie światło: chłodne światło dzienne od strony okien (`GL_LIGHT2`, reflektor);
  - włączone są `LOCAL_VIEWER` i `SEPARATE_SPECULAR_COLOR`, żeby odblaski były poprawne także na teksturach;
  - materiały ustawia się jawnie przez `geo::setMaterial` (wcześniej `GL_COLOR_MATERIAL` był włączany i wyłączany w różnych plikach).
- Tekstura cegieł jest bardzo ciemna (średnio 35/255), więc jest rozjaśniana ×2 przy wczytaniu (`Room.cpp`, `loadTexture(..., 2.0f)`).
- Tekstury mają mipmapy i filtrowanie anizotropowe, a bardzo duże obrazy są zmniejszane do 2048 px.

## 3. Dopasowanie elementów
- **Okno**:
  - mur ma 20 cm grubości i ościeża;
  - jest ościeżnica ze słupkiem, dwa skrzydła w każdym oknie, szprosy, klamki, parapet wewnętrzny i zewnętrzny;
  - skrajne skrzydła otwierają się do środka w 30-sekundowym cyklu, a klamka obraca się przed otwarciem;
  - za oknem widać niebo, trawnik, wzgórza i drzewa. Krajobraz jest rysowany tylko w otworach okiennych (bufor szablonu), więc tło wokół pokoju zostaje bez zmian;
  - szyby są półprzezroczyste i odbijają światło lamp.
- **Laptop**:
  - wymiary prawdziwego laptopa 15,6";
  - klawiatura ma pełny układ QWERTY: rząd F1–F12, w każdym rzędzie 15 jednostek szerokości, Backspace, Enter i Shift mają właściwe szerokości, a strzałki góra/dół mają połowę wysokości;
  - napisy na klawiszach są zbudowane z trójkątów (czcionka `stb_easy_font`);
  - wcześniej klawisze nachodziły na siebie i wystawały poza obudowę, a układ był odbity lustrzanie (Tab po prawej stronie);
  - jest touchpad i walcowy zawias;
  - zamknięta klapa leży dokładnie na klawiszach;
  - ekran pokazuje pulpit.
- **Biurko**: wysokość 75 cm. Wcześniej miało ok. 130 cm: nogi zaczynały się na podłodze (y = -0,5), a blat leżał na y = 0,8.
- **Komoda i szafa**: płyty o grubości 18 mm, nóżki stoją na podłodze (wcześniej wchodziły w podłogę), są uchwyty-relingi, a wnętrze szafy widać po otwarciu drzwi.
- **Doniczka**: bryła obrotowa ma rant i wnętrze. **Roślina**: łodygi to krzywe Béziera, a liście to wygięte powierzchnie parametryczne.
- **Dywan**: zamiast jednego wachlarza z długich trójkątów jest siatka biegunowa o równej gęstości.

## 4. Inne poprawki
- Rzutowanie: proporcje okna są poprawne (wcześniej obraz był rozciągnięty w poziomie), kąt widzenia to 60°, a bliska płaszczyzna jest na 5 cm (wcześniej meble bliżej niż 1 m były obcinane). Perspektywa przelicza się przy zmianie rozmiaru okna i po F11.
- Ścieżki do tekstur i `gui_help.png` są szukane w kilku katalogach (`Assets.cpp`), więc program działa z `build/Release` i z `out/build/x64-Debug`.
- Każdy plik `.cpp` jest kompilowany osobno, a `Room.cpp` nie dołącza już innych plików `.cpp` przez `#include`. Wcześniej świeża konfiguracja CMake dodałaby te pliki drugi raz i kompilacja kończyłaby się błędami.
- Pliki źródłowe są zapisane w UTF-8. Dla MSVC CMake dodaje flagę `/utf-8`.
- MSAA (wygładzanie krawędzi) ma fallback dla kart bez wsparcia.
- Kamera startuje przy otwartym narożniku i widać od razu całe wnętrze.

## Budowanie
Tak jak wcześniej: otwórz folder w Visual Studio (CMake) albo:
```
cmake -S . -B build
cmake --build build --config Release
```
Jeśli zostały stare katalogi `build/` lub `out/`, CMake sam się przekonfiguruje (zmienił się `CMakeLists.txt`). W razie problemów usuń je.

## Parametry do zmiany
| Co | Gdzie |
|---|---|
| gęstość siatki | `geo::gridStep` w `src/core/Geometry.cpp` (0.05 = 5 cm) |
| wymiary pokoju, okien, pozycje świateł | `src/objects/Objects.h` (namespace `layout`) |
| barwa i zasięg świateł | `Room::setupLighting()` w `src/objects/Room.cpp` |
| cykle animacji (szafa, laptop, okno) | `Room::update()` |
