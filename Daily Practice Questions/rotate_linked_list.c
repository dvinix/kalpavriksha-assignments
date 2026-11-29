#include<stdio.h>
#include<stdlib.h>

struct Node{

    int data;
    struct Node *next;
};


struct Node *createNode(int data){

    struct Node* newNode = (struct Node*)malloc(sizeof(struct Node));

    newNode->data = data;
    newNode->next = NULL;

    return newNode;
    
}

struct Node *rotate(struct Node* head, int k){


    if(k == 0 || head == NULL){
        return head;
    }

    struct Node* curr = head;
    int len = 1;

    while(curr->next){
        curr = curr->next;
        len++;
    }

    k %= len;

    if(k==0){
        return head;    
    }

    curr->next = head;

    curr = head;
    for(int i=1; i < k; i++){
        curr = curr->next;
    }
    head = curr->next;
    
    curr->next = NULL;
    return head;
}


void printList(struct Node *head){

    while(head){

        printf("%d", head->data);
        if (head->next != NULL) {
            printf("->");
        }
        head = head->next;
    }

    printf("\n");

}

int main()
{

    struct Node *head = createNode(10);
    head->next = createNode(20);
    head->next->next = createNode(30);
    head->next->next->next = createNode(40);

    head = rotate(head, 6);
    printList(head);
    return 0;
}