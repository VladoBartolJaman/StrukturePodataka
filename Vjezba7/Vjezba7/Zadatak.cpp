#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAME 64

typedef struct _dir* Position;
typedef struct _dir {
    char name[MAX_NAME];
    Position sibling;
    Position child;
} Dir;

typedef struct _stack* StackPosition;
typedef struct _stack {
    Position dir;
    StackPosition next;
} Stack;

Position createDirectory(const char* name);
Position findSubdirectory(Position current, const char* name);
int makeDirectory(Position current, const char* name);
void listDirectory(Position current);
void freeTree(Position node);

int push(StackPosition head, Position dir);
Position pop(StackPosition head);
void freeStack(StackPosition head);
void printStackAncestors(StackPosition node);
void printPrompt(StackPosition stackHead, Position current);

int readLine(char* buffer, int size);
int readMenuChoice(void);
void printMenu(void);

int main(void) {
    Position root = createDirectory("C:");
    if (root == NULL) {
        printf("Greska pri alokaciji memorije za korijenski direktorij.\n");
        return EXIT_FAILURE;
    }

    Position current = root;
    Stack stackHead = { NULL, NULL };

    int running = 1;
    char dirName[MAX_NAME];

    while (running) {
        printMenu();
        printPrompt(&stackHead, current);
        printf(" Odabir: ");

        int choice = readMenuChoice();

        switch (choice) {
        case 1:
            printf("Unesite naziv novog direktorija: ");
            if (readLine(dirName, MAX_NAME)) {
                makeDirectory(current, dirName);
            }
            break;

        case 2:
            printf("Unesite naziv poddirektorija: ");
            if (readLine(dirName, MAX_NAME)) {
                Position target = findSubdirectory(current, dirName);
                if (target == NULL) {
                    printf("Direktorij '%s' nije pronaden.\n", dirName);
                } else if (push(&stackHead, current) != 0) {
                    printf("Greska pri alokaciji memorije za stog.\n");
                } else {
                    current = target;
                }
            }
            break;

        case 3: {
            Position parent = pop(&stackHead);
            if (parent == NULL) {
                printf("Vec se nalazite u korijenskom direktoriju.\n");
            } else {
                current = parent;
            }
            break;
        }

        case 4:
            printf("Sadrzaj direktorija ");
            if (stackHead.next != NULL) {
                printStackAncestors(stackHead.next);
            }
            printf("%s\\\n", current->name);
            listDirectory(current);
            break;

        case 5:
            running = 0;
            printf("Izlaz iz programa.\n");
            break;

        default:
            printf("Neispravan odabir. Molimo unesite broj od 1 do 5.\n");
            break;
        }

        printf("\n");
    }

    freeStack(&stackHead);
    freeTree(root);

    return EXIT_SUCCESS;
}

Position createDirectory(const char* name) {
    Position newDir = (Position)malloc(sizeof(Dir));
    if (newDir == NULL) {
        return NULL;
    }

    strncpy(newDir->name, name, MAX_NAME - 1);
    newDir->name[MAX_NAME - 1] = '\0';
    newDir->sibling = NULL;
    newDir->child = NULL;

    return newDir;
}

Position findSubdirectory(Position current, const char* name) {
    if (current == NULL || name == NULL) {
        return NULL;
    }

    Position temp = current->child;
    while (temp != NULL) {
        if (strcmp(temp->name, name) == 0) {
            return temp;
        }
        temp = temp->sibling;
    }

    return NULL;
}

int makeDirectory(Position current, const char* name) {
    if (current == NULL || name == NULL || name[0] == '\0') {
        printf("Naziv direktorija ne moze biti prazan.\n");
        return -1;
    }

    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0 ||
        strchr(name, '/') != NULL || strchr(name, '\\') != NULL) {
        printf("Neispravan naziv direktorija.\n");
        return -1;
    }

    if (findSubdirectory(current, name) != NULL) {
        printf("Direktorij '%s' vec postoji.\n", name);
        return -1;
    }

    Position newDir = createDirectory(name);
    if (newDir == NULL) {
        printf("Greska pri alokaciji memorije.\n");
        return -1;
    }

    // Abecedno umetanje u vezanu listu poddirektorija
    if (current->child == NULL || strcmp(newDir->name, current->child->name) < 0) {
        newDir->sibling = current->child;
        current->child = newDir;
    } else {
        Position temp = current->child;
        while (temp->sibling != NULL && strcmp(newDir->name, temp->sibling->name) > 0) {
            temp = temp->sibling;
        }
        newDir->sibling = temp->sibling;
        temp->sibling = newDir;
    }

    printf("Direktorij '%s' je uspjesno kreiran.\n", newDir->name);
    return 0;
}

void listDirectory(Position current) {
    if (current == NULL) {
        return;
    }

    Position temp = current->child;
    if (temp == NULL) {
        printf("  <Direktorij je prazan>\n");
        return;
    }

    while (temp != NULL) {
        printf("  [DIR] %s\n", temp->name);
        temp = temp->sibling;
    }
}

void freeTree(Position node) {
    if (node == NULL) {
        return;
    }

    freeTree(node->child);
    freeTree(node->sibling);
    free(node);
}

int push(StackPosition head, Position dir) {
    if (head == NULL || dir == NULL) {
        return -1;
    }

    StackPosition newNode = (StackPosition)malloc(sizeof(Stack));
    if (newNode == NULL) {
        return -1;
    }

    newNode->dir = dir;
    newNode->next = head->next;
    head->next = newNode;

    return 0;
}

Position pop(StackPosition head) {
    if (head == NULL || head->next == NULL) {
        return NULL;
    }

    StackPosition toDelete = head->next;
    Position dir = toDelete->dir;
    head->next = toDelete->next;
    free(toDelete);

    return dir;
}

void freeStack(StackPosition head) {
    if (head == NULL) {
        return;
    }

    while (head->next != NULL) {
        pop(head);
    }
}

void printStackAncestors(StackPosition node) {
    if (node == NULL) {
        return;
    }

    printStackAncestors(node->next);
    printf("%s\\", node->dir->name);
}

void printPrompt(StackPosition stackHead, Position current) {
    if (stackHead->next == NULL) {
        printf("%s\\>", current->name);
    } else {
        printStackAncestors(stackHead->next);
        printf("%s>", current->name);
    }
}

int readLine(char* buffer, int size) {
    if (fgets(buffer, size, stdin) == NULL) {
        return 0;
    }

    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
        len--;
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    if (len > 0 && buffer[len - 1] == '\r') {
        buffer[len - 1] = '\0';
    }

    return 1;
}

int readMenuChoice(void) {
    char line[32];
    if (!readLine(line, sizeof(line))) {
        return 5;
    }

    int choice = -1;
    char extra;
    if (sscanf(line, " %d %c", &choice, &extra) != 1) {
        return -1;
    }

    return choice;
}

void printMenu(void) {
    printf("=== SIMULACIJA DOS DIREKTORIJA ===\n");
    printf("1 - md (novi direktorij)\n");
    printf("2 - cd dir (ulazak u poddirektorij)\n");
    printf("3 - cd.. (povratak u prethodni direktorij)\n");
    printf("4 - dir (ispis sadrzaja direktorija)\n");
    printf("5 - izlaz\n");
}

