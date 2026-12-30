# linux_http_server

Serwer HTTP dla systemu Linux napisany w C++20. Projekt powstał jako baza większej platformy. Domyślnie działa bez bazy danych.

## Funkcje

- Serwer TCP z kolejką połączeń i pulą wątków roboczych.
- Odbiór żądań i wysyłanie odpowiedzi z użyciem `poll()` i osobnymi limitami czasu.
- Routing żądań HTTP do funkcji obsługi.
- Własny moduł parsowania i serializacji JSON z obsługą zagnieżdżonych obiektów i tablic.
- Autorski koder UTF-8 zapisuje punkty kodowe Unicode w 1–4 bajtach za pomocą operacji bitowych, niezależnie od ustawień regionalnych systemu. Parser JSON obsługuje pojedyncze sekwencje (np. `\u0142` → `ł`) oraz pary surogatów UTF-16 (np. `\uD83D\uDE00` → 😀).
- Opcjonalny [moduł SQL](#obsługa-bazy-danych) z pulą połączeń ODBC.

## Struktura projektu

| Katalog lub plik | Zawartość |
|---|---|
| `mainApp.cpp` | Punkt wejścia programu, obsługa argumentów, inicjalizacja serwera i zamykanie aplikacji. |
| `headers/mainApp.h` | Deklaracje funkcji głównego modułu. |
| `httpServer/` | Serwer TCP/HTTP, parsowanie żądań i odpowiedzi oraz routing. |
| `jsonConvert/` | Funkcje parsowania i serializacji JSON. |
| `initDataEnv/` | Struktura `dataConnections` i zapis binarnego pliku konfiguracyjnego. |
| `sql_module/` | Moduł ODBC z pulą połączeń i przykładową funkcją korzystającą z puli. |
| `linux_http_server.sln` | Rozwiązanie Visual Studio. |
| `linux_http_server_.vcxproj` | Projekt C++ dla zdalnego systemu Linux. |
| `bin/x64/Debug/mainApp.out` | Plik wykonywalny z dołączonej konfiguracji Debug x64; po przebudowaniu użyj bieżącego pliku wynikowego. |

## Wymagania

- Visual Studio z zainstalowanymi narzędziami do rozwoju C++ dla systemu Linux;
- maszyna Linux dostępna przez SSH, np. Ubuntu na VPS albo Ubuntu w VMware;
- kompilator C++, narzędzia budowania i biblioteki wymagane przez konfigurację projektu;
- dla modułu SQL: unixODBC oraz sterownik PostgreSQL ODBC.

Konfiguracja `Debug|x64` w projekcie używa standardu C++20 i odwołuje się do biblioteki `odbc`.

## Połączenie Visual Studio z maszyną Linux

Najpierw upewnij się, że na Ubuntu działa serwer SSH. W razie potrzeby zainstaluj i uruchom go:

```bash
sudo apt update
sudo apt install openssh-server build-essential unixodbc-dev
sudo systemctl enable --now ssh
```

Ścieżka do menedżera połączeń zależy od wersji i języka interfejsu:

- Visual Studio 2022: **Tools > Options > Cross Platform > Connection Manager**.
- Visual Studio 2026 w polskiej wersji językowej: **Narzędzia > Menedżer połączeń**.

W menedżerze wybierz **Add/Dodaj** i podaj adres hosta, port SSH (zwykle `22`), nazwę użytkownika Linux oraz sposób uwierzytelniania. Następnie wybierz tę maszynę w konfiguracji projektu.

W projekcie otwórz **Właściwości projektu > Ogólne** i ustaw **Zdalny katalog główny** na katalog nadrzędny, np.:

```text
/home/uzytkownik/projekty
```

Nie dopisuj tam nazwy projektu. Visual Studio tworzy podkatalog zgodny z nazwą projektu, w tym przypadku `linux_http_server`.

Aby uruchamiać serwer z Visual Studio, ustaw w konfiguracji Debug x64 poniższe argumenty po utworzeniu pliku konfiguracyjnego.

```text
--dataEnv .dataEnv
```

Można je zmienić w **Właściwości projektu > Debugowanie > Argumenty programu**. Do kompilacji wybierz konfigurację `Debug|x64` i użyj polecenia **Build Solution/Kompiluj rozwiązanie**.

## Uruchamianie serwera

W [mainApp.cpp](mainApp.cpp) funkcja `main()` przekazuje adres IPv4 jako drugi argument wywołania `httpServer->init_server(dataConnect.port, "127.0.0.1")`. Adres `127.0.0.1` umożliwia dostęp tylko z tej samej maszyny, również przez lokalny Nginx. Aby nasłuchiwać na innym interfejsie, wpisz jego adres IPv4 w drugim argumencie i przebuduj projekt. Port jest odczytywany z pliku wskazanego przez `--dataEnv`.

Wybierz jeden z dwóch formatów konfiguracji. Sposób odczytu określa kod w [mainApp.cpp](mainApp.cpp). Nazwa pliku jest dowolna, a ścieżki względne są liczone od katalogu roboczego programu.

### Plik binarny generowany przez program (domyślnie)

Na maszynie z Linuksem przejdź do katalogu z plikiem wykonywalnym i utwórz konfigurację dla wybranego portu.

```bash
cd /sciezka/do/linux_http_server/bin/x64/Debug
./mainApp.out --initDataEnv .dataEnv 56580
```

Opcja `--initDataEnv` tworzy lub nadpisuje plik binarny ze strukturą `dataConnections`, która zawiera tylko port HTTP. Po zapisaniu pliku program kończy działanie.

Uruchom serwer z tego samego katalogu. Przy kolejnych uruchomieniach wystarczy samo polecenie poniżej.

```bash
./mainApp.out --dataEnv .dataEnv
```

W Visual Studio na pierwsze uruchomienie ustaw argumenty `--initDataEnv .dataEnv 56580`, a następnie zmień je na `--dataEnv .dataEnv`. W obu przypadkach użyj tego samego katalogu roboczego lub podaj pełną ścieżkę do pliku na Linuksie.

### Plik tekstowy utworzony ręcznie

Odczyt tekstowy jest zakomentowany w [mainApp.cpp](mainApp.cpp). Aby korzystać z pliku utworzonego w edytorze, wybierz ten wariant przed kompilacją.

1. Na początku `main()` odkomentuj deklaracje `datConnections_map` i `dataConnections_fields`.
2. W sekcji odczytu konfiguracji odkomentuj cały blok od `char value[50];` do `dataConnect.port = atoi(datConnections_map["port"].c_str());` włącznie.
3. Zakomentuj odczyt binarny od `pl.seekg(0, ios_base::beg);` do końca bloku `if (pl.gcount() != sizeof(dataConnections))`, w tym wywołanie `pl.read(...)`. Pozostaw wspólne otwarcie pliku i końcowe `pl.close();`.
4. Przebuduj projekt.

W katalogu z programem utwórz plik tekstowy, np. w edytorze nano.

```bash
nano .data_env
```

W pierwszym wierszu wpisz sam numer portu, bez cudzysłowów i bez prefiksu `port=`.

```text
56580
```

Zapisz plik klawiszami **Ctrl+O**, potwierdź **Enter** i zamknij edytor klawiszami **Ctrl+X**. Uruchom serwer poleceniem

```bash
./mainApp.out --dataEnv .data_env
```

Do zmiany portu w tym wariancie wystarczy edycja pliku i ponowne uruchomienie serwera. Opcja `--initDataEnv` zapisuje format binarny, więc pomiń ją przy konfiguracji tekstowej.

## Zatrzymywanie serwera

Domyślnie `mainApp_commands(true)` w [mainApp.cpp](mainApp.cpp) włącza konsolę. Wpisz `close` i naciśnij **Enter** albo użyj **Ctrl+C**.

Aby uruchamiać serwer bez obsługi poleceń z konsoli, zmień wywołanie na `mainApp_commands(false)` i przebuduj projekt. W obu trybach serwer odbiera przez `signalfd` sygnały `SIGINT` (**Ctrl+C**), `SIGTERM` i `SIGQUIT`.

## Pula wątków i limity

Wartości w [httpServer.h](httpServer/httpServer.h) obowiązują po przebudowaniu projektu.

| Stała | Wartość | Znaczenie |
|---|---:|---|
| `THREAD_POOL_COUNT` | 10 | Liczba wątków roboczych. |
| `MAX_ACCEPT_SOCKETS_COUNT` | 200 | Limit gniazd oczekujących w kolejce. Wartość `0` wyłącza limit. |
| `MAX_READ_SOCKET_TIMEOUT` | 6000 ms | Czas na odczyt całego żądania od pobrania gniazda z kolejki. |
| `MAX_SEND_SOCKET_TIMEOUT` | 6000 ms | Czas na wysłanie całej odpowiedzi. |
| `MAX_REQ_BUFFER` | 25 000 B | Bufor żądania HTTP. Na linię żądania, nagłówki, separatory i treść przypada łącznie 24 999 B. Ostatni bajt jest zarezerwowany na `\0`. |
| `MAX_RESP_BUFFER` | 25 000 B | Bufor odpowiedzi HTTP obejmujący linię statusu, nagłówki, separatory i treść. |
| `MAX_REQUEST_HEADERS` | 200 | Limit nagłówków żądania. |
| `MAX_REQUEST_PARAMS` | 200 | Limit parametrów żądania. |

### Limity JSON

W [jsonConv.h](jsonConvert/jsonConv.h) stała `MAX_PARSER_RECURSIVE_DEPP_COUNT` wynosi `45`. Parser liczy obiekt główny jako poziom 0. Każdy zagnieżdżony obiekt lub tablica zwiększa poziom o 1. Próba wejścia na poziom 46 kończy się błędem `-1`.

W [routerFunc.cpp](httpServer/routerFunc.cpp) funkcja `get_json()` używa bufora `jsonBuffer` o rozmiarze 25 000 B do serializacji JSON. Cała odpowiedź wraz z nagłówkami musi się również zmieścić w buforze `MAX_RESP_BUFFER`.

## Endpointy HTTP

Serwer obsługuje jedno żądanie na połączenie TCP (`Connection: close`).

- `GET /` — zwraca prostą stronę HTML ze statusem serwera;
- `GET /getJson` — zwraca przykładowy obiekt JSON.
- `POST /` — przyjmuje obiekt JSON i zwraca jego zawartość jako JSON z kodem `200 OK`. Akceptuje nagłówek `Content-Type: application/json`, również z parametrem `charset=utf-8`. Formatowanie odpowiedzi może różnić się od formatowania żądania.

## Przykładowa konfiguracja Nginx

W tym przykładzie aplikacja nasłuchuje lokalnie na `127.0.0.1:56580`. Nginx działa na tej samej maszynie i przekazuje do aplikacji żądania przychodzące na port `56570`. Dostosuj `server_name` do adresu maszyny lub nazwy domeny, a port w `proxy_pass` do portu z pliku konfiguracyjnego.

```nginx
server {
    listen 56570;
    server_name api.example.com;

    location / {
        proxy_pass http://127.0.0.1:56580;
        proxy_set_header Host $host;
        proxy_set_header X-Original-URI $request_uri;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
    }
}
```

## Obsługa bazy danych

Moduł `sql_module` jest opcjonalny. W [mainApp.cpp](mainApp.cpp) jego inicjalizacja i zamykanie są zakomentowane. Funkcja `initConnection()` tworzy pulę ośmiu połączeń. Metoda `exampleFunction()` pokazuje, jak pobrać połączenie z puli i zwrócić je po wykonaniu własnego zapytania.

### Konfiguracja ODBC na Ubuntu

Zainstaluj unixODBC i sterownik PostgreSQL, a następnie wyświetl listę zarejestrowanych sterowników.

```bash
sudo apt install unixodbc unixodbc-dev odbc-postgresql odbcinst
odbcinst -q -d
```

Moduł używa sterownika `PostgreSQL UNICODE`. Konfiguracja `Debug|x64` zawiera już zależność `odbc`. W innych konfiguracjach ustaw ją w **Konsolidator > Dane wejściowe > Zależności bibliotek** (`odbc;%(LibraryDependencies)`).

### Podłączenie modułu do aplikacji

1. Przygotuj dane dla konstruktora `sql_module` w kolejności host, nazwa bazy, użytkownik, hasło i port bazy. Hasło pobieraj z chronionego źródła poza repozytorium i argumentami programu.
2. Jeśli chcesz przechowywać dodatkowe ustawienia w pliku konfiguracji, rozszerz strukturę `dataConnections` w [initDataEnv.h](initDataEnv/initDataEnv.h) i odpowiednio dostosuj odczyt. W wariancie binarnym dostosuj też `initDataEnv(...)` oraz obsługę `--initDataEnv` i wygeneruj plik ponownie.
3. W `mainApp.cpp` odkomentuj tworzenie obiektu `sql_module` i wywołanie `initConnection()` wraz z obsługą wyniku. Dopasuj argumenty konstruktora do wybranego źródła konfiguracji.
4. Odkomentuj zamykanie połączeń i usuwanie obiektu modułu po zakończeniu pracy wątków serwera. Przebuduj projekt.

## Dokumentacja Visual Studio

- [Łączenie Visual Studio z docelowym systemem Linux](https://learn.microsoft.com/en-us/cpp/linux/connect-to-your-remote-linux-computer?view=msvc-170)
- [Tworzenie projektów C++ dla Linuksa w Visual Studio](https://learn.microsoft.com/en-us/cpp/build/get-started-linux-cmake?view=msvc-170)

## Licencja

Projekt jest udostępniany na licencji MIT. Pełna treść licencji znajduje się w pliku [LICENSE](LICENSE). Licencja pozwala używać, modyfikować i rozpowszechniać kod, również komercyjnie, pod warunkiem zachowania informacji o prawach autorskich i treści licencji.

Licencje zewnętrznych bibliotek i narzędzi używanych przez projekt pozostają niezależne od licencji tego repozytorium.
