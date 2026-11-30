#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_NAZIV 128
#define MAX_DATUM 16
#define MAX_RED 256

typedef struct Artikl {
    char naziv[MAX_NAZIV];
    int kolicina;
    double cijena;
    struct Artikl* sljedeci;
} Artikl;

typedef struct Racun {
    char datum[MAX_DATUM];
    Artikl* artikli;
    struct Racun* sljedeci;
} Racun;

void trim(char* str) {
    if (str == NULL) {
        return;
    }

    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r' || isspace((unsigned char)str[len - 1]))) {
        len--;
        str[len] = '\0';
    }

    size_t start = 0;
    while (str[start] != '\0' && isspace((unsigned char)str[start])) {
        start++;
    }

    if (start > 0) {
        memmove(str, str + start, strlen(str + start) + 1);
    }
}

Artikl* kreiraj_artikl(const char* naziv, int kolicina, double cijena) {
    Artikl* novi = (Artikl*)malloc(sizeof(Artikl));
    if (novi == NULL) {
        perror("Greska pri alokaciji memorije za artikl");
        exit(EXIT_FAILURE);
    }
    strncpy(novi->naziv, naziv, MAX_NAZIV - 1);
    novi->naziv[MAX_NAZIV - 1] = '\0';
    novi->kolicina = kolicina;
    novi->cijena = cijena;
    novi->sljedeci = NULL;
    return novi;
}

void ubaci_artikl_sortirano(Artikl** glava, const char* naziv, int kolicina, double cijena) {
    Artikl* novi = kreiraj_artikl(naziv, kolicina, cijena);

    if (*glava == NULL || strcmp(novi->naziv, (*glava)->naziv) < 0) {
        novi->sljedeci = *glava;
        *glava = novi;
        return;
    }

    Artikl* trenutni = *glava;
    while (trenutni->sljedeci != NULL && strcmp(trenutni->sljedeci->naziv, novi->naziv) < 0) {
        trenutni = trenutni->sljedeci;
    }

    novi->sljedeci = trenutni->sljedeci;
    trenutni->sljedeci = novi;
}

Racun* kreiraj_racun(const char* datum) {
    Racun* novi = (Racun*)malloc(sizeof(Racun));
    if (novi == NULL) {
        perror("Greska pri alokaciji memorije za racun");
        exit(EXIT_FAILURE);
    }
    strncpy(novi->datum, datum, MAX_DATUM - 1);
    novi->datum[MAX_DATUM - 1] = '\0';
    novi->artikli = NULL;
    novi->sljedeci = NULL;
    return novi;
}

Racun* ubaci_racun_sortirano(Racun** glava, const char* datum) {
    if (*glava == NULL || strcmp(datum, (*glava)->datum) < 0) {
        Racun* novi = kreiraj_racun(datum);
        novi->sljedeci = *glava;
        *glava = novi;
        return novi;
    }

    Racun* trenutni = *glava;
    while (trenutni->sljedeci != NULL && strcmp(trenutni->sljedeci->datum, datum) <= 0) {
        trenutni = trenutni->sljedeci;
    }

    if (strcmp(trenutni->datum, datum) == 0) {
        return trenutni;
    }

    Racun* novi = kreiraj_racun(datum);
    novi->sljedeci = trenutni->sljedeci;
    trenutni->sljedeci = novi;
    return novi;
}

void ucitaj_racun(Racun** glava_racuna, const char* putanja_datoteke) {
    FILE* fp = fopen(putanja_datoteke, "r");
    if (fp == NULL) {
        fprintf(stderr, "Upozorenje: Ne mogu otvoriti datoteku racuna '%s'.\n", putanja_datoteke);
        return;
    }

    char red[MAX_RED];
    if (fgets(red, sizeof(red), fp) == NULL) {
        fprintf(stderr, "Upozorenje: Datoteka '%s' je prazna.\n", putanja_datoteke);
        fclose(fp);
        return;
    }

    trim(red);
    if (strlen(red) == 0) {
        fprintf(stderr, "Upozorenje: Nedostaje datum u '%s'.\n", putanja_datoteke);
        fclose(fp);
        return;
    }

    Racun* racun = ubaci_racun_sortirano(glava_racuna, red);

    while (fgets(red, sizeof(red), fp) != NULL) {
        trim(red);
        if (strlen(red) == 0) {
            continue;
        }

        char* zadnji_zarez = strrchr(red, ',');
        if (zadnji_zarez == NULL) {
            continue;
        }
        *zadnji_zarez = '\0';
        char* cijena_str = zadnji_zarez + 1;

        char* predzadnji_zarez = strrchr(red, ',');
        if (predzadnji_zarez == NULL) {
            continue;
        }
        *predzadnji_zarez = '\0';
        char* kolicina_str = predzadnji_zarez + 1;

        char* naziv_str = red;

        trim(naziv_str);
        trim(kolicina_str);
        trim(cijena_str);

        int kolicina = atoi(kolicina_str);
        double cijena = atof(cijena_str);

        if (strlen(naziv_str) > 0 && kolicina > 0) {
            ubaci_artikl_sortirano(&(racun->artikli), naziv_str, kolicina, cijena);
        }
    }

    fclose(fp);
}

void ispisi_racune(const Racun* glava) {
    printf("\n--- Ucitani racuni (sortirani po datumu) ---\n");
    const Racun* r = glava;
    while (r != NULL) {
        printf("Datum: %s\n", r->datum);
        const Artikl* a = r->artikli;
        if (a == NULL) {
            printf("  (nema artikala)\n");
        }
        while (a != NULL) {
            printf("  - %-20s | kolicina: %4d | cijena: %6.2f\n", a->naziv, a->kolicina, a->cijena);
            a = a->sljedeci;
        }
        r = r->sljedeci;
    }
    printf("--------------------------------------------\n\n");
}

void upit_artikl_period(const Racun* glava, const char* trazeni_artikl,
    const char* od_datum, const char* do_datum,
    int* ukupna_kolicina, double* ukupno_potroseno) {
    *ukupna_kolicina = 0;
    *ukupno_potroseno = 0.0;

    const Racun* r = glava;
    while (r != NULL) {
        if (strcmp(r->datum, od_datum) >= 0 && strcmp(r->datum, do_datum) <= 0) {
            const Artikl* a = r->artikli;
            while (a != NULL) {
                if (strcmp(a->naziv, trazeni_artikl) == 0) {
                    *ukupna_kolicina += a->kolicina;
                    *ukupno_potroseno += a->kolicina * a->cijena;
                }
                a = a->sljedeci;
            }
        }
        r = r->sljedeci;
    }
}

void oslobodi_memoriju(Racun* glava) {
    while (glava != NULL) {
        Racun* temp_r = glava;
        glava = glava->sljedeci;

        Artikl* a = temp_r->artikli;
        while (a != NULL) {
            Artikl* temp_a = a;
            a = a->sljedeci;
            free(temp_a);
        }
        free(temp_r);
    }
}

int main(void) {
    const char* popis_datoteka = "racuni.txt";
    FILE* fp = fopen(popis_datoteka, "r");
    if (fp == NULL) {
        perror("Greska pri otvaranju datoteke racuni.txt");
        return EXIT_FAILURE;
    }

    Racun* glava_racuna = NULL;
    char naziv_datoteke[MAX_RED];

    while (fgets(naziv_datoteke, sizeof(naziv_datoteke), fp) != NULL) {
        trim(naziv_datoteke);
        if (strlen(naziv_datoteke) > 0) {
            ucitaj_racun(&glava_racuna, naziv_datoteke);
        }
    }
    fclose(fp);

    ispisi_racune(glava_racuna);

    char trazeni_artikl[MAX_NAZIV];
    char od_datum[MAX_DATUM];
    char do_datum[MAX_DATUM];

    printf("Unesite naziv artikla: ");
    if (fgets(trazeni_artikl, sizeof(trazeni_artikl), stdin) == NULL) {
        oslobodi_memoriju(glava_racuna);
        return EXIT_FAILURE;
    }
    trim(trazeni_artikl);

    printf("Unesite pocetni datum (YYYY-MM-DD): ");
    if (fgets(od_datum, sizeof(od_datum), stdin) == NULL) {
        oslobodi_memoriju(glava_racuna);
        return EXIT_FAILURE;
    }
    trim(od_datum);

    printf("Unesite zavrsni datum (YYYY-MM-DD): ");
    if (fgets(do_datum, sizeof(do_datum), stdin) == NULL) {
        oslobodi_memoriju(glava_racuna);
        return EXIT_FAILURE;
    }
    trim(do_datum);

    int ukupna_kolicina = 0;
    double ukupno_potroseno = 0.0;

    upit_artikl_period(glava_racuna, trazeni_artikl, od_datum, do_datum,
        &ukupna_kolicina, &ukupno_potroseno);

    printf("\nRezultat upita za artikl '%s' u razdoblju [%s .. %s]:\n",
        trazeni_artikl, od_datum, do_datum);
    printf("Ukupna kolicina: %d\n", ukupna_kolicina);
    printf("Ukupno potroseno: %.2f\n", ukupno_potroseno);

    oslobodi_memoriju(glava_racuna);
    return EXIT_SUCCESS;
}
