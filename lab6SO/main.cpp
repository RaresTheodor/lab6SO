#include <windows.h>
#include <iostream>
#include <time.h>

using namespace std;

// structura pentru datele pe care le impartim
struct date_comune {
    int contor;
};

int main() {
    // variabile pentru handlere
    HANDLE hMapFile;
    HANDLE hSemafor;
    date_comune* pDate;

    // 1. creare memorie partajata (shared memory)
    // incerc sa creez un fisier mapat in memorie. daca exista deja, doar imi da handle la el
    hMapFile = CreateFileMappingA(
        INVALID_HANDLE_VALUE,    // foloseste memoria ram (paging file)
        NULL,                    // securitate default
        PAGE_READWRITE,          // sa pot citi si scrie
        0,                       // marime high
        sizeof(date_comune),     // marime low (cat ocupa structura mea)
        "Local\\MemorieLab"      // numele zonei de memorie (trebuie sa fie la fel in ambele procese)
    );

    if (hMapFile == NULL) {
        cout << "eroare la crearea memoriei: " << GetLastError() << endl;
        return 1;
    }

    // verific daca eu am creat memoria (sunt primul proces) sau doar m-am conectat
    bool sunt_primul = (GetLastError() != ERROR_ALREADY_EXISTS);

    // 2. maparea memoriei
    pDate = (date_comune*)MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(date_comune));

    if (pDate == NULL) {
        cout << "nu am putut mapa vederea: " << GetLastError() << endl;
        CloseHandle(hMapFile);
        return 1;
    }

    // 3. creare semafor
    // semaforul il fac cu valoarea 1 initial (ca un mutex), ca sa poata intra doar unul
    hSemafor = CreateSemaphoreA(NULL, 1, 1, "Local\\SemaforLab");

    if (hSemafor == NULL) {
        cout << "eroare la semafor: " << GetLastError() << endl;
        return 1;
    }

    // initializare
    if (sunt_primul) {
        pDate->contor = 1;
        cout << "sunt procesul master. am initializat contorul cu 1." << endl;
    } else {
        cout << "sunt proces worker. m-am conectat la memorie." << endl;
    }

    // seed pentru random ca sa nu fie la fel mereu
    srand(GetCurrentProcessId() ^ time(NULL));

    cout << "incep bucla..." << endl;

    while (true) {
        // 4. astept semaforul (operatia p sau wait)
        WaitForSingleObject(hSemafor, INFINITE);

        // ozna critica

        // citesc memoria sa vad daca am terminat
        if (pDate->contor >= 1000) {
            // eliberez semaforul inainte sa ies ca sa nu ramana blocat
            ReleaseSemaphore(hSemafor, 1, NULL);
            break;
        }

        // logica cu banul: 1 sau 2
        // (rand() % 2) da 0 sau 1. adun 1 ca sa fie 1 sau 2.
        int banul = (rand() % 2) + 1;

        // variabila ca sa stiu daca am afisat ceva tura asta
        bool am_scris = false;

        // cat timp cade 2, scriu in memorie
        while (banul == 2 && pDate->contor < 1000) {
            pDate->contor++;
            cout << "[proces " << GetCurrentProcessId() << "] a picat 2 -> scriu: " << pDate->contor << endl;
            am_scris = true;

            // dau iar cu banul sa vad daca mai continui
            banul = (rand() % 2) + 1;
        }


        // =sfarsit zona critica

        // 5. eliberez semaforul (operatia v sau signal)
        // acum celalalt proces poate sa intre
        ReleaseSemaphore(hSemafor, 1, NULL);

        Sleep(20);
    }

    cout << "gata. valoare finala: " << pDate->contor << endl;

    // curatenie
    UnmapViewOfFile(pDate);
    CloseHandle(hMapFile);
    CloseHandle(hSemafor);

    cout << "apasa enter sa iesi";
    cin.get();

    return 0;
}
