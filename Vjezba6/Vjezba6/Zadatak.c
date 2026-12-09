#define _CRT_SECURE_NO_WARNINGS

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAME 128
#define MAX_LINE 256
#define RECEIPTS_FILE "racuni.txt"

typedef struct _date {
    int year;
    int month;
    int day;
} Date;

typedef struct _article* PositionArticle;
typedef struct _article {
    char name[MAX_NAME];
    int quantity;
    double price;
    PositionArticle next;
} Article;

typedef struct _receipt* PositionReceipt;
typedef struct _receipt {
    Date date;
    Article articleHead;
    PositionReceipt next;
} Receipt;

static void trimWhitespace(char* str);
static int compareCaseInsensitive(const char* a, const char* b);
static int isLeapYear(int year);
static int daysInMonth(int year, int month);
static int parseDate(const char* str, Date* outDate);
static int compareDates(Date a, Date b);

static PositionArticle createArticle(const char* name, int quantity, double price);
static int insertArticleSorted(PositionArticle head, const char* name, int quantity, double price);
static void freeArticles(PositionArticle head);

static PositionReceipt createReceipt(Date date);
static PositionReceipt insertReceiptSorted(PositionReceipt head, PositionReceipt newReceipt);
static int readSingleReceipt(PositionReceipt receiptHead, const char* filename);
static int loadReceiptsFromFile(PositionReceipt receiptHead, const char* listFilename);
static void printReceipts(PositionReceipt receiptHead);
static void freeReceipts(PositionReceipt receiptHead);

static void queryArticle(PositionReceipt receiptHead, const char* articleName,
                         Date startDate, Date endDate,
                         int* totalQuantity, double* totalSpent);
static int readLineFromStdin(char* buffer, size_t size);
static int readDateFromUser(const char* prompt, Date* outDate);

int main(void) {
    Receipt receiptHead = { {0, 0, 0}, {"", 0, 0.0, NULL}, NULL };
    char articleName[MAX_NAME];
    char answer[16];
    Date startDate;
    Date endDate;
    int totalQuantity = 0;
    double totalSpent = 0.0;

    if (loadReceiptsFromFile(&receiptHead, RECEIPTS_FILE) != 0) {
        freeReceipts(&receiptHead);
        return EXIT_FAILURE;
    }

    if (receiptHead.next == NULL) {
        printf("Nijedan racun nije ucitan.\n");
        freeReceipts(&receiptHead);
        return EXIT_SUCCESS;
    }

    printf("=== Ucitani racuni (sortirani po datumu i artiklima) ===\n");
    printReceipts(&receiptHead);

    while (1) {
        printf("\n=== Upit o potrosnji artikla ===\n");
        printf("Unesite naziv artikla: ");
        if (!readLineFromStdin(articleName, sizeof(articleName))) {
            break;
        }
        trimWhitespace(articleName);
        if (articleName[0] == '\0') {
            printf("Naziv artikla ne smije biti prazan.\n");
            continue;
        }

        if (!readDateFromUser("Unesite pocetni datum (YYYY-MM-DD): ", &startDate)) {
            break;
        }
        if (!readDateFromUser("Unesite zavrsni datum (YYYY-MM-DD): ", &endDate)) {
            break;
        }

        if (compareDates(startDate, endDate) > 0) {
            printf("Greska: Pocetni datum je veci od zavrsnog datuma.\n");
            continue;
        }

        queryArticle(&receiptHead, articleName, startDate, endDate, &totalQuantity, &totalSpent);

        printf("\nRezultat upita za artikl \"%s\" (%04d-%02d-%02d do %04d-%02d-%02d):\n",
               articleName,
               startDate.year, startDate.month, startDate.day,
               endDate.year, endDate.month, endDate.day);
        printf("  Kupljena kolicina: %d\n", totalQuantity);
        printf("  Ukupno potroseno:  %.2f\n", totalSpent);

        printf("\nZelite li postaviti novi upit? (d/n): ");
        if (!readLineFromStdin(answer, sizeof(answer))) {
            break;
        }
        trimWhitespace(answer);
        if (tolower((unsigned char)answer[0]) != 'd') {
            break;
        }
    }

    freeReceipts(&receiptHead);
    return EXIT_SUCCESS;
}

static void trimWhitespace(char* str) {
    char* start = str;
    size_t len;

    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }

    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }

    len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[len - 1] = '\0';
        len--;
    }
}

static int compareCaseInsensitive(const char* a, const char* b) {
    unsigned char ca;
    unsigned char cb;

    while (*a != '\0' && *b != '\0') {
        ca = (unsigned char)tolower((unsigned char)*a);
        cb = (unsigned char)tolower((unsigned char)*b);
        if (ca != cb) {
            return (int)ca - (int)cb;
        }
        a++;
        b++;
    }

    ca = (unsigned char)tolower((unsigned char)*a);
    cb = (unsigned char)tolower((unsigned char)*b);
    return (int)ca - (int)cb;
}

static int isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static int daysInMonth(int year, int month) {
    static const int days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month - 1];
}

static int parseDate(const char* str, Date* outDate) {
    Date temp;
    char extra;

    if (sscanf(str, " %d-%d-%d %c", &temp.year, &temp.month, &temp.day, &extra) != 3) {
        return 0;
    }
    if (temp.year < 1 || temp.month < 1 || temp.month > 12) {
        return 0;
    }
    if (temp.day < 1 || temp.day > daysInMonth(temp.year, temp.month)) {
        return 0;
    }

    *outDate = temp;
    return 1;
}

static int compareDates(Date a, Date b) {
    if (a.year != b.year) {
        return a.year - b.year;
    }
    if (a.month != b.month) {
        return a.month - b.month;
    }
    return a.day - b.day;
}

static PositionArticle createArticle(const char* name, int quantity, double price) {
    PositionArticle node = (PositionArticle)malloc(sizeof(Article));
    if (node == NULL) {
        fprintf(stderr, "Greska: Nedovoljno memorije za artikl.\n");
        return NULL;
    }

    strncpy(node->name, name, MAX_NAME - 1);
    node->name[MAX_NAME - 1] = '\0';
    node->quantity = quantity;
    node->price = price;
    node->next = NULL;
    return node;
}

static int insertArticleSorted(PositionArticle head, const char* name, int quantity, double price) {
    PositionArticle prev = head;
    PositionArticle newNode;
    int cmp;

    while (prev->next != NULL) {
        cmp = compareCaseInsensitive(prev->next->name, name);
        if (cmp > 0) {
            break;
        }
        if (cmp == 0 && fabs(prev->next->price - price) < 1e-9) {
            prev->next->quantity += quantity;
            return 0;
        }
        prev = prev->next;
    }

    newNode = createArticle(name, quantity, price);
    if (newNode == NULL) {
        return -1;
    }

    newNode->next = prev->next;
    prev->next = newNode;
    return 0;
}

static void freeArticles(PositionArticle head) {
    PositionArticle curr = head->next;
    PositionArticle temp;

    while (curr != NULL) {
        temp = curr;
        curr = curr->next;
        free(temp);
    }
    head->next = NULL;
}

static PositionReceipt createReceipt(Date date) {
    PositionReceipt node = (PositionReceipt)malloc(sizeof(Receipt));
    if (node == NULL) {
        fprintf(stderr, "Greska: Nedovoljno memorije za racun.\n");
        return NULL;
    }

    node->date = date;
    node->articleHead.name[0] = '\0';
    node->articleHead.quantity = 0;
    node->articleHead.price = 0.0;
    node->articleHead.next = NULL;
    node->next = NULL;
    return node;
}

static PositionReceipt insertReceiptSorted(PositionReceipt head, PositionReceipt newReceipt) {
    PositionReceipt prev = head;

    while (prev->next != NULL && compareDates(prev->next->date, newReceipt->date) <= 0) {
        prev = prev->next;
    }

    newReceipt->next = prev->next;
    prev->next = newReceipt;
    return newReceipt;
}

static int readSingleReceipt(PositionReceipt receiptHead, const char* filename) {
    FILE* fp = fopen(filename, "r");
    char line[MAX_LINE];
    Date receiptDate;
    PositionReceipt newReceipt;
    char name[MAX_NAME];
    int quantity;
    double price;
    char extra;

    if (fp == NULL) {
        fprintf(stderr, "Upozorenje: Ne mogu otvoriti datoteku racuna \"%s\".\n", filename);
        return -1;
    }

    /* Prvi neprazan red mora biti datum u formatu YYYY-MM-DD */
    receiptDate.year = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        trimWhitespace(line);
        if (line[0] != '\0') {
            if (!parseDate(line, &receiptDate)) {
                fprintf(stderr, "Greska: Neispravan datum \"%s\" u datoteci \"%s\".\n", line, filename);
                fclose(fp);
                return -1;
            }
            break;
        }
    }

    if (receiptDate.year == 0) {
        fprintf(stderr, "Greska: Datoteka \"%s\" je prazna.\n", filename);
        fclose(fp);
        return -1;
    }

    newReceipt = createReceipt(receiptDate);
    if (newReceipt == NULL) {
        fclose(fp);
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        trimWhitespace(line);
        if (line[0] == '\0') {
            continue;
        }

        if (sscanf(line, " %127[^,], %d , %lf %c", name, &quantity, &price, &extra) != 3) {
            fprintf(stderr, "Upozorenje: Preskacem neispravan red \"%s\" u datoteci \"%s\".\n", line, filename);
            continue;
        }

        trimWhitespace(name);
        if (name[0] == '\0' || quantity < 0 || price < 0.0) {
            fprintf(stderr, "Upozorenje: Neispravni podaci artikla \"%s\" u datoteci \"%s\".\n", line, filename);
            continue;
        }

        if (insertArticleSorted(&newReceipt->articleHead, name, quantity, price) != 0) {
            freeArticles(&newReceipt->articleHead);
            free(newReceipt);
            fclose(fp);
            return -1;
        }
    }

    fclose(fp);
    insertReceiptSorted(receiptHead, newReceipt);
    return 0;
}

static int loadReceiptsFromFile(PositionReceipt receiptHead, const char* listFilename) {
    FILE* fp = fopen(listFilename, "r");
    char line[MAX_LINE];

    if (fp == NULL) {
        fprintf(stderr, "Greska: Ne mogu otvoriti datoteku \"%s\".\n", listFilename);
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        trimWhitespace(line);
        if (line[0] == '\0') {
            continue;
        }
        readSingleReceipt(receiptHead, line);
    }

    fclose(fp);
    return 0;
}

static void printReceipts(PositionReceipt receiptHead) {
    PositionReceipt currReceipt = receiptHead->next;
    PositionArticle currArticle;

    while (currReceipt != NULL) {
        printf("\nRacun [%04d-%02d-%02d]:\n",
               currReceipt->date.year,
               currReceipt->date.month,
               currReceipt->date.day);

        currArticle = currReceipt->articleHead.next;
        if (currArticle == NULL) {
            printf("  (nema artikala)\n");
        }
        while (currArticle != NULL) {
            printf("  - %-20s | kol: %3d | cijena: %.2f\n",
                   currArticle->name,
                   currArticle->quantity,
                   currArticle->price);
            currArticle = currArticle->next;
        }

        currReceipt = currReceipt->next;
    }
}

static void freeReceipts(PositionReceipt receiptHead) {
    PositionReceipt curr = receiptHead->next;
    PositionReceipt temp;

    while (curr != NULL) {
        temp = curr;
        curr = curr->next;
        freeArticles(&temp->articleHead);
        free(temp);
    }
    receiptHead->next = NULL;
}

static void queryArticle(PositionReceipt receiptHead, const char* articleName,
                         Date startDate, Date endDate,
                         int* totalQuantity, double* totalSpent) {
    PositionReceipt currReceipt = receiptHead->next;
    PositionArticle currArticle;
    int cmp;

    *totalQuantity = 0;
    *totalSpent = 0.0;

    while (currReceipt != NULL) {
        if (compareDates(currReceipt->date, startDate) < 0) {
            currReceipt = currReceipt->next;
            continue;
        }
        if (compareDates(currReceipt->date, endDate) > 0) {
            break;
        }

        currArticle = currReceipt->articleHead.next;
        while (currArticle != NULL) {
            cmp = compareCaseInsensitive(currArticle->name, articleName);
            if (cmp == 0) {
                *totalQuantity += currArticle->quantity;
                *totalSpent += (double)currArticle->quantity * currArticle->price;
            } else if (cmp > 0) {
                break;
            }
            currArticle = currArticle->next;
        }

        currReceipt = currReceipt->next;
    }
}

static int readLineFromStdin(char* buffer, size_t size) {
    int ch;

    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }

    if (strchr(buffer, '\n') == NULL) {
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    return 1;
}

static int readDateFromUser(const char* prompt, Date* outDate) {
    char line[MAX_LINE];

    while (1) {
        printf("%s", prompt);
        if (!readLineFromStdin(line, sizeof(line))) {
            return 0;
        }
        trimWhitespace(line);
        if (parseDate(line, outDate)) {
            return 1;
        }
        printf("Neispravan format datuma. Koristite YYYY-MM-DD (npr. 2024-03-15).\n");
    }
}
