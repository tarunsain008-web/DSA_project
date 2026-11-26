#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN 64

typedef struct Node {
    char name[NAME_LEN];
    int isFolder;            // 1 = folder, 0 = file
    struct Node *firstChild; // Left pointer in binary tree (inside folder)
    struct Node *nextSibling;// Right pointer in binary tree (same level)
} Node;

/* Helper: allocate a new file or folder node */
Node *createNode(const char *name, int isFolder) {
    Node *node = (Node *)malloc(sizeof(Node));
    if (!node) {
        perror("malloc failed");
        exit(EXIT_FAILURE);
    }
    snprintf(node->name, NAME_LEN, "%s", name);
    node->isFolder = isFolder;
    node->firstChild = NULL;
    node->nextSibling = NULL;
    return node;
}

/* =========================================================================
 * MODULE 1: Folder and File Creation Module
 * - Create root, add folders/files under a parent folder
 * - Preorder / Postorder traversals, count files/folders, compute tree height
 * ========================================================================= */
Node *findNode(Node *root, const char *name) {
    if (!root) return NULL;
    if (strcmp(root->name, name) == 0) return root;

    Node *found = findNode(root->firstChild, name);
    if (found) return found;

    return findNode(root->nextSibling, name);
}

int addEntry(Node *root, const char *parentName, const char *name, int isFolder) {
    Node *parent = findNode(root, parentName);
    if (!parent) {
        printf("Parent '%s' not found.\n", parentName);
        return 0;
    }
    if (!parent->isFolder) {
        printf("'%s' is a file, not a folder.\n", parentName);
        return 0;
    }
    if (findNode(root, name) != NULL) {
        printf("Name '%s' already exists.\n", name);
        return 0;
    }

    Node *child = createNode(name, isFolder);
    if (!parent->firstChild) {
        parent->firstChild = child;
    } else {
        Node *curr = parent->firstChild;
        while (curr->nextSibling) curr = curr->nextSibling;
        curr->nextSibling = child;
    }
    return 1;
}

void traversePreorder(Node *node) {
    if (!node) return;
    printf("%s%s ", node->name, node->isFolder ? "/" : "");
    traversePreorder(node->firstChild);
    traversePreorder(node->nextSibling);
}

void traversePostorder(Node *node) {
    if (!node) return;
    traversePostorder(node->firstChild);
    traversePostorder(node->nextSibling);
    printf("%s%s ", node->name, node->isFolder ? "/" : "");
}

void countItems(Node *node, int *folders, int *files) {
    if (!node) return;
    if (node->isFolder) (*folders)++;
    else (*files)++;
    countItems(node->firstChild, folders, files);
    countItems(node->nextSibling, folders, files);
}

/* Max nesting depth of folders/files from this node downward (root = height 1) */
int treeHeight(Node *node) {
    if (!node) return 0;
    int childHeight = 0;
    Node *c = node->firstChild;
    while (c) {
        int h = treeHeight(c);
        if (h > childHeight) childHeight = h;
        c = c->nextSibling;
    }
    return 1 + childHeight;
}

/* =========================================================================
 * MODULE 2: Delete and Rename Module
 * - Delete a file or folder along with its entire subtree
 * - Rename an existing file or folder
 * ========================================================================= */
void freeSubtree(Node *node) {
    if (!node) return;
    freeSubtree(node->firstChild);
    freeSubtree(node->nextSibling);
    free(node);
}

/* Detaches target (and its nextSibling chain) carefully while keeping siblings */
static Node *deleteFromList(Node *head, const char *target, int *deleted) {
    Node *prev = NULL, *curr = head;
    while (curr) {
        if (strcmp(curr->name, target) == 0) {
            Node *nextSib = curr->nextSibling;
            curr->nextSibling = NULL; // Isolate subtree so siblings stay intact
            freeSubtree(curr);
            *deleted = 1;
            if (prev) {
                prev->nextSibling = nextSib;
                return head;
            }
            return nextSib;
        }
        curr->firstChild = deleteFromList(curr->firstChild, target, deleted);
        prev = curr;
        curr = curr->nextSibling;
    }
    return head;
}

int deleteNode(Node *root, const char *target) {
    if (!root || strcmp(root->name, target) == 0) {
        printf("Cannot delete root folder.\n");
        return 0;
    }
    int deleted = 0;
    root->firstChild = deleteFromList(root->firstChild, target, &deleted);
    if (!deleted) printf("'%s' not found.\n", target);
    return deleted;
}

int renameNode(Node *root, const char *oldName, const char *newName) {
    if (findNode(root, newName) != NULL) {
        printf("Name '%s' already exists.\n", newName);
        return 0;
    }
    Node *target = findNode(root, oldName);
    if (!target) {
        printf("'%s' not found.\n", oldName);
        return 0;
    }
    snprintf(target->name, NAME_LEN, "%s", newName);
    return 1;
}

/* =========================================================================
 * MODULE 3: Search Module
 * - Search file or folder by name and print its full path
 * ========================================================================= */
int printPathHelper(Node *curr, const char *target, char *pathSoFar) {
    if (!curr) return 0;

    char nextPath[512];
    if (strcmp(pathSoFar, "/") == 0)
        snprintf(nextPath, sizeof(nextPath), "/%s", curr->name);
    else
        snprintf(nextPath, sizeof(nextPath), "%s/%s", pathSoFar, curr->name);

    if (strcmp(curr->name, target) == 0) {
        printf("Found (%s): %s\n", curr->isFolder ? "Folder" : "File", nextPath);
        return 1;
    }

    if (printPathHelper(curr->firstChild, target, nextPath)) return 1;
    return printPathHelper(curr->nextSibling, target, pathSoFar);
}

void searchAndPrintPath(Node *root, const char *target) {
    if (!printPathHelper(root, target, "/")) {
        printf("'%s' not found.\n", target);
    }
}

/* =========================================================================
 * MODULE 4: Directory Display Module
 * - Display indented folder/file hierarchy
 * ========================================================================= */
void displayDirectory(Node *node, int depth) {
    if (!node) return;
    for (int i = 0; i < depth; i++) printf("  ");
    printf("|-- %s%s\n", node->name, node->isFolder ? "/" : "");

    displayDirectory(node->firstChild, depth + 1);
    displayDirectory(node->nextSibling, depth);
}

int main(void) {
    Node *root = createNode("root", 1);

    /* Seed sample hierarchy */
    addEntry(root, "root", "docs", 1);
    addEntry(root, "root", "notes.txt", 0);
    addEntry(root, "docs", "project", 1);
    addEntry(root, "project", "main.c", 0);

    int choice;
    char a[NAME_LEN], b[NAME_LEN];

    while (1) {
        printf("\n--- File & Folder Hierarchy Simulator ---\n");
        printf("1. Add Folder   2. Add File      3. Stats & Traversals\n");
        printf("4. Delete Node  5. Rename Node   6. Search Path\n");
        printf("7. Display Dir  0. Exit\n");
        printf("Choice: ");
        if (scanf("%d", &choice) != 1) break;

        switch (choice) {
            case 1:
                printf("Parent folder & new folder name: ");
                scanf("%63s %63s", a, b);
                addEntry(root, a, b, 1);
                break;
            case 2:
                printf("Parent folder & new file name: ");
                scanf("%63s %63s", a, b);
                addEntry(root, a, b, 0);
                break;
            case 3: {
                int folders = 0, files = 0;
                countItems(root, &folders, &files);
                printf("Folders: %d | Files: %d | Nesting Height: %d\n",
                       folders, files, treeHeight(root));
                printf("Preorder:  "); traversePreorder(root); printf("\n");
                printf("Postorder: "); traversePostorder(root); printf("\n");
                break;
            }
            case 4:
                printf("Name to delete (with subtree): ");
                scanf("%63s", a);
                deleteNode(root, a);
                break;
            case 5:
                printf("Old name & new name: ");
                scanf("%63s %63s", a, b);
                renameNode(root, a, b);
                break;
            case 6:
                printf("Name to search: ");
                scanf("%63s", a);
                searchAndPrintPath(root, a);
                break;
            case 7:
                displayDirectory(root, 0);
                break;
            case 0:
                freeSubtree(root);
                return 0;
            default:
                printf("Invalid choice.\n");
        }
    }

    freeSubtree(root);
    return 0;
}