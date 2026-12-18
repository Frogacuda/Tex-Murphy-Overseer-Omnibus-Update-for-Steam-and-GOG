class ArchiveList {
    struct Node {
        Node *previous, *next;
        void* value;
    };
    Node *head, *cursor;
    int count, index;
public:
    ArchiveList();
    ~ArchiveList();
    void Remove();
    unsigned char InsertAfter(void*);
    void* First();
    void* Current();
    void* Next();
    int Count();
    int LastIndex();
};

ArchiveList::ArchiveList() : head(nullptr), cursor(nullptr), count(0), index(0) {}

void* ArchiveList::First()
{
    if (!head) return nullptr;
    index = 0;
    cursor = head;
    return cursor->value;
}

void* ArchiveList::Current() { return cursor->value; }
int ArchiveList::Count() { return count; }
int ArchiveList::LastIndex() { return count - 1; }

// The list is circular. After the last member both the index and node wrap.
void* ArchiveList::Next()
{
    if (!Count()) return nullptr;
    index = (index + 1) % count;
    cursor = cursor->next;
    return cursor->value;
}

ArchiveList::~ArchiveList()
{
    for (index = 0; index < count; ++index) {
        Node* next = cursor->next;
        releaseStorage(cursor);
        cursor = next;
    }
}

void ArchiveList::Remove()
{
    if (count > 1) {
        Node* next = cursor->next;
        if (cursor == head) head = next;
        next->previous = cursor->previous;
        cursor->previous->next = next;
        releaseStorage(cursor);
        cursor = next;
        index %= --count;
    } else if (count == 1) {
        count = 0;
        head = nullptr;
        releaseStorage(cursor);
        cursor = nullptr;
    }
}
