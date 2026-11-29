#include<stdio.h>
#include<stdlib.h>


struct Node {

    int data;
    struct Node* prev;
    struct Node* next;
};


struct Node *createNode(int data){

    struct Node* newNode = (struct Node*)malloc(sizeof(struct Node));

    newNode->data = data;
    newNode->next = NULL;
    newNode->prev = NULL;
    return newNode;
}


struct Node* rotateDLL(struct Node* head, int p){

    struct Node* tail = head;

    while(tail->next){
        tail = tail->next;
    }

    tail->next = head;
    head->prev = tail;

    for(int i=1; i <= p; i++){
        head = head->next;
        tail = tail->next;
    }

    tail->next = NULL;
    head->prev = NULL;

}

void printList(struct Node* head) {
    struct Node* curr = head;
    while (curr) {
        printf("%d", curr->data);
        if (curr->next) printf(" ");
        curr = curr->next;
    }
    printf("\n");
}

int main() {
  
    struct Node* head = createNode(2);
    head->next = createNode(6);
    head->next->prev = head;
    head->next->next = createNode(5);
    head->next->next->prev = head->next;
    head->next->next->next = createNode(4);
    head->next->next->next->prev = head->next->next;

    int p = 3;
    head = rotateDLL(head, p);
    printList(head);

    return 0;
}