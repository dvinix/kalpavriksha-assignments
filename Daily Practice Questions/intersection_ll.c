#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>

struct Node{

    int data;
    struct Node *next;
};

struct Node* createNode(int data){

    struct Node* newNode = (struct Node*)malloc(sizeof(struct Node));

    newNode->data = data;
    newNode->next = NULL;
    return newNode;
}

struct Node* intersection(struct Node* head1, struct Node* head2){

    struct Node* head = NULL;
    struct Node* tail = NULL;

    while(head1 && head2){

        if(head1->data == head2->data){

            struct Node* newNode = createNode(head1->data);
            
            if(!head){
                head = newNode;
                tail = newNode;
            }else{
                tail->next = newNode;
                tail = newNode;
            }

            head1 = head1->next;
            head2 = head2->next;

        }else if(head1->data < head2->data){
            head1 = head1->next;
        }else{
            head2 = head2->next;
        }
    }

    return head;
}

struct Node* unionLL(struct Node* head1, struct Node* head2){

    bool seen[100] = {false};

    struct Node* dummy = NULL;
    struct Node* tail = NULL;

    while(head1){

        if(!seen[head1->data]){
            seen[head1->data] = true;

            struct Node* newNode = createNode(head1->data);

            if(!dummy){ dummy = tail = newNode;}
            else{
                tail->next = newNode;
                tail = newNode;
            }
        }

        head1 = head1->next;
    }

    while(head2){

        if(!seen[head2->data]){
            seen[head2->data] = true;
            
            struct Node* newNode = createNode(head2->data);

            if(!dummy){
                dummy = tail = newNode;
            }else{
                tail->next = newNode;
                tail = newNode;
            }
        }

        head2 = head2->next;
    }

    return dummy;


}
