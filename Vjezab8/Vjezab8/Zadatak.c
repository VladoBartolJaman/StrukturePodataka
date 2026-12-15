/*
 * Napisati program koji omogucava rad s binarnim stablom pretrazivanja.
 * Treba omoguciti unosenje novog elementa u stablo, ispis elemenata
 * (inorder, preorder, postorder i level order), brisanje i pronalazenje
 * nekog elementa.
 */

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>

#define USPJEH (0)
#define GRESKA_ALOKACIJE (-1)

/* ---------- Cvor stabla ---------- */
struct _cvor;
typedef struct _cvor* Pozicija;
typedef struct _cvor {
    int el;
    Pozicija lijevo;
    Pozicija desno;
} Cvor;

/* ---------- Red (za level order ispis) ---------- */
struct _red;
typedef struct _red* PozicijaReda;
typedef struct _red {
    Pozicija cvor;
    PozicijaReda next;
} Red;

/* ---------- Deklaracije funkcija ---------- */
Pozicija StvoriCvor(int x);
Pozicija Unesi(Pozicija p, int x);
Pozicija Trazi(Pozicija p, int x);
Pozicija TraziMin(Pozicija p);
Pozicija TraziMax(Pozicija p);
Pozicija Izbrisi(Pozicija p, int x);
int Inorder(Pozicija p);
int Preorder(Pozicija p);
int Postorder(Pozicija p);
int LevelOrder(Pozicija p);
int UredRed(PozicijaReda head, Pozicija cvor);
Pozicija IzRedaa(PozicijaReda head);
Pozicija ObrisiStablo(Pozicija p);
int UcitajBroj(const char* poruka, int* x);
void Izbornik(void);

int main(void)
{
    Pozicija root = NULL;
    Pozicija temp = NULL;
    int izbor = -1;
    int x = 0;

    do {
        Izbornik();
        if (UcitajBroj("Vas izbor: ", &izbor) != USPJEH)
            break;

        switch (izbor) {
        case 1:
            if (UcitajBroj("Unesite element: ", &x) == USPJEH)
                root = Unesi(root, x);
            break;
        case 2:
            printf("Inorder: ");
            Inorder(root);
            printf("\n");
            break;
        case 3:
            printf("Preorder: ");
            Preorder(root);
            printf("\n");
            break;
        case 4:
            printf("Postorder: ");
            Postorder(root);
            printf("\n");
            break;
        case 5:
            printf("Level order: ");
            LevelOrder(root);
            printf("\n");
            break;
        case 6:
            if (UcitajBroj("Element za pronaci: ", &x) == USPJEH) {
                temp = Trazi(root, x);
                if (temp)
                    printf("Element %d postoji u stablu (adresa %p).\n", temp->el, (void*)temp);
                else
                    printf("Element %d ne postoji u stablu.\n", x);
            }
            break;
        case 7:
            if (UcitajBroj("Element za brisanje: ", &x) == USPJEH) {
                if (Trazi(root, x)) {
                    root = Izbrisi(root, x);
                    printf("Element %d je izbrisan.\n", x);
                }
                else
                    printf("Element %d ne postoji u stablu.\n", x);
            }
            break;
        case 0:
            printf("Kraj programa.\n");
            break;
        default:
            printf("Pogresan izbor!\n");
            break;
        }
    } while (izbor != 0);

    root = ObrisiStablo(root);
    return USPJEH;
}

void Izbornik(void)
{
    printf("\n========== BINARNO STABLO PRETRAZIVANJA ==========\n");
    printf("1 - Unos novog elementa\n");
    printf("2 - Ispis inorder\n");
    printf("3 - Ispis preorder\n");
    printf("4 - Ispis postorder\n");
    printf("5 - Ispis level order\n");
    printf("6 - Pronadi element\n");
    printf("7 - Izbrisi element\n");
    printf("0 - Izlaz\n");
    printf("==================================================\n");
}

int UcitajBroj(const char* poruka, int* x)
{
    int c;
    printf("%s", poruka);
    while (scanf("%d", x) != 1) {
        if (feof(stdin))
            return EOF;
        while ((c = getchar()) != '\n' && c != EOF)
            ; /* ocisti krivi unos */
        printf("Neispravan unos, pokusajte ponovno: ");
    }
    return USPJEH;
}

Pozicija StvoriCvor(int x)
{
    Pozicija q = (Pozicija)malloc(sizeof(Cvor));
    if (!q) {
        printf("Greska pri alokaciji memorije!\n");
        return NULL;
    }
    q->el = x;
    q->lijevo = NULL;
    q->desno = NULL;
    return q;
}

/* Rekurzivni unos; duplikati se ne unose */
Pozicija Unesi(Pozicija p, int x)
{
    if (p == NULL)
        return StvoriCvor(x);

    if (x < p->el)
        p->lijevo = Unesi(p->lijevo, x);
    else if (x > p->el)
        p->desno = Unesi(p->desno, x);
    else
        printf("Element %d vec postoji u stablu!\n", x);

    return p;
}

Pozicija Trazi(Pozicija p, int x)
{
    while (p != NULL && p->el != x)
        p = (x < p->el) ? p->lijevo : p->desno;
    return p;
}

Pozicija TraziMin(Pozicija p)
{
    if (p == NULL)
        return NULL;
    while (p->lijevo != NULL)
        p = p->lijevo;
    return p;
}

Pozicija TraziMax(Pozicija p)
{
    if (p == NULL)
        return NULL;
    while (p->desno != NULL)
        p = p->desno;
    return p;
}

Pozicija Izbrisi(Pozicija p, int x)
{
    Pozicija temp = NULL;

    if (p == NULL)
        return NULL;

    if (x < p->el)
        p->lijevo = Izbrisi(p->lijevo, x);
    else if (x > p->el)
        p->desno = Izbrisi(p->desno, x);
    else {
        if (p->lijevo != NULL && p->desno != NULL) {
            /* dva djeteta: zamijeni s najmanjim iz desnog podstabla */
            temp = TraziMin(p->desno);
            p->el = temp->el;
            p->desno = Izbrisi(p->desno, temp->el);
        }
        else {
            /* nula ili jedno dijete */
            temp = p;
            p = (p->lijevo != NULL) ? p->lijevo : p->desno;
            free(temp);
        }
    }
    return p;
}

int Inorder(Pozicija p)
{
    if (p == NULL)
        return USPJEH;
    Inorder(p->lijevo);
    printf("%d ", p->el);
    Inorder(p->desno);
    return USPJEH;
}

int Preorder(Pozicija p)
{
    if (p == NULL)
        return USPJEH;
    printf("%d ", p->el);
    Preorder(p->lijevo);
    Preorder(p->desno);
    return USPJEH;
}

int Postorder(Pozicija p)
{
    if (p == NULL)
        return USPJEH;
    Postorder(p->lijevo);
    Postorder(p->desno);
    printf("%d ", p->el);
    return USPJEH;
}

/* Dodaje cvor na kraj reda */
int UredRed(PozicijaReda head, Pozicija cvor)
{
    PozicijaReda q = NULL;
    PozicijaReda zadnji = head;

    q = (PozicijaReda)malloc(sizeof(Red));
    if (!q) {
        printf("Greska pri alokaciji memorije!\n");
        return GRESKA_ALOKACIJE;
    }
    q->cvor = cvor;
    q->next = NULL;

    while (zadnji->next != NULL)
        zadnji = zadnji->next;
    zadnji->next = q;

    return USPJEH;
}

/* Skida cvor s pocetka reda */
Pozicija IzRedaa(PozicijaReda head)
{
    PozicijaReda prvi = head->next;
    Pozicija cvor = NULL;

    if (prvi == NULL)
        return NULL;

    cvor = prvi->cvor;
    head->next = prvi->next;
    free(prvi);
    return cvor;
}

int LevelOrder(Pozicija p)
{
    Red head = { NULL, NULL };
    Pozicija trenutni = NULL;

    if (p == NULL)
        return USPJEH;

    UredRed(&head, p);
    while (head.next != NULL) {
        trenutni = IzRedaa(&head);
        printf("%d ", trenutni->el);
        if (trenutni->lijevo)
            UredRed(&head, trenutni->lijevo);
        if (trenutni->desno)
            UredRed(&head, trenutni->desno);
    }
    return USPJEH;
}

Pozicija ObrisiStablo(Pozicija p)
{
    if (p == NULL)
        return NULL;
    ObrisiStablo(p->lijevo);
    ObrisiStablo(p->desno);
    free(p);
    return NULL;
}

