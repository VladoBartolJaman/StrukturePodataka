#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define N 10
#define RAND_MIN_EXCL 10   /* interval <10, 90> je otvoren -> 11..89 */
#define RAND_MAX_EXCL 90
#define FILE_NAME "stablo.txt"

#define SUCCESS 0
#define ALLOCATION_ERROR -1
#define FILE_ERROR -2

struct _node;
typedef struct _node* Position;
typedef struct _node {
	int value;
	Position left;
	Position right;
} Node;

Position createNode(int value);
Position insert(Position root, int value);
int replace(Position root);
int printInorder(Position root);
int writeInorder(FILE* fp, Position root);
int deleteTree(Position root);
int randomInRange(int minExcl, int maxExcl);

int main()
{
	int numbers[N] = { 2, 5, 7, 8, 11, 1, 4, 2, 3, 7 };
	Position root = NULL;
	Position randomRoot = NULL;
	FILE* fp = NULL;
	int i = 0;

	/* ---------------- a) i b) - predefinirani niz ---------------- */
	for (i = 0; i < N; i++) {
		root = insert(root, numbers[i]);
		if (!root) return ALLOCATION_ERROR;
	}

	printf("a) Inorder nakon insert:  ");
	printInorder(root);
	printf("\n");

	replace(root);

	printf("b) Inorder nakon replace: ");
	printInorder(root);
	printf("\n\n");

	deleteTree(root);
	root = NULL;

	/* ---------------- c) slucajni brojevi + datoteka ---------------- */
	srand((unsigned)time(NULL));

	printf("c) Generirani brojevi:    ");
	for (i = 0; i < N; i++) {
		int value = randomInRange(RAND_MIN_EXCL, RAND_MAX_EXCL);
		printf("%d ", value);
		randomRoot = insert(randomRoot, value);
		if (!randomRoot) return ALLOCATION_ERROR;
	}
	printf("\n");

	fp = fopen(FILE_NAME, "w");
	if (!fp) {
		printf("Greska pri otvaranju datoteke %s!\n", FILE_NAME);
		deleteTree(randomRoot);
		return FILE_ERROR;
	}

	fprintf(fp, "Inorder nakon insert:  ");
	writeInorder(fp, randomRoot);
	fprintf(fp, "\n");

	printf("   Inorder nakon insert:  ");
	printInorder(randomRoot);
	printf("\n");

	replace(randomRoot);

	fprintf(fp, "Inorder nakon replace: ");
	writeInorder(fp, randomRoot);
	fprintf(fp, "\n");

	printf("   Inorder nakon replace: ");
	printInorder(randomRoot);
	printf("\n");

	fclose(fp);
	printf("\nRezultati su upisani u datoteku \"%s\".\n", FILE_NAME);

	deleteTree(randomRoot);
	return SUCCESS;
}

Position createNode(int value)
{
	Position newNode = (Position)malloc(sizeof(Node));
	if (!newNode) {
		printf("Greska pri alokaciji memorije!\n");
		return NULL;
	}
	newNode->value = value;
	newNode->left = NULL;
	newNode->right = NULL;
	return newNode;
}

/*
 * a) Veci ili jednaki elementi idu LIJEVO, manji idu DESNO
 *    (tako nastaje stablo sa Slike 1). Vraca pokazivac na korijen.
 */
Position insert(Position root, int value)
{
	if (root == NULL)
		return createNode(value);

	if (value >= root->value) {
		Position tmp = insert(root->left, value);
		if (!tmp) return NULL;
		root->left = tmp;
	}
	else {
		Position tmp = insert(root->right, value);
		if (!tmp) return NULL;
		root->right = tmp;
	}

	return root;
}

/*
 * b) Svaki cvor zamjenjuje se sumom svih svojih potomaka
 *    (prije zamjene). Funkcija vraca sumu ORIGINALNIH vrijednosti
 *    cijelog podstabla (ukljucujuci i sam cvor) kako bi roditelj
 *    mogao izracunati svoju novu vrijednost.
 */
int replace(Position root)
{
	int oldValue = 0;
	int leftSum = 0;
	int rightSum = 0;

	if (root == NULL)
		return 0;

	oldValue = root->value;
	leftSum = replace(root->left);
	rightSum = replace(root->right);

	root->value = leftSum + rightSum;

	return root->value + oldValue;
}

int printInorder(Position root)
{
	if (root == NULL)
		return SUCCESS;

	printInorder(root->left);
	printf("%d ", root->value);
	printInorder(root->right);

	return SUCCESS;
}

int writeInorder(FILE* fp, Position root)
{
	if (root == NULL)
		return SUCCESS;

	writeInorder(fp, root->left);
	fprintf(fp, "%d ", root->value);
	writeInorder(fp, root->right);

	return SUCCESS;
}

int deleteTree(Position root)
{
	if (root == NULL)
		return SUCCESS;

	deleteTree(root->left);
	deleteTree(root->right);
	free(root);

	return SUCCESS;
}

/* Vraca slucajan broj iz otvorenog intervala <minExcl, maxExcl>, tj. 11..89 */
int randomInRange(int minExcl, int maxExcl)
{
	return minExcl + 1 + rand() % (maxExcl - minExcl - 1);
}

