// CLinkedList: a singly linked list with head, tail and count, and its element base CLinkedListElement; shared by
// every file that uses them (PortReadiness step 3.3).
//
// From the original: the names and member functions (mangled names). Inferred: the members and their names
// (LinkedList.cpp, which defines the functions).
#ifndef GAME_CLINKEDLIST_H
#define GAME_CLINKEDLIST_H

class CLinkedListElement {
public:
    CLinkedListElement* next;

    ~CLinkedListElement();
    CLinkedListElement();
};

class CLinkedList {
public:
    CLinkedListElement* head;
    CLinkedListElement* tail;
    int count;

    bool IsEmpty();
    void RemoveElement(CLinkedListElement*);
    void AddElementAtEnd(CLinkedListElement*);
    void AddElementAtBeginning(CLinkedListElement*);
    ~CLinkedList();
    CLinkedList();
};

#endif
