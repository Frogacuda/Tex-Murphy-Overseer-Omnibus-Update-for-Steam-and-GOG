#include "record-actions.h"

extern "C" int BeginPanelPulse(PulseTarget* panel)
{
    if (!panel) return 0;
    panel->prepare();
    panel->state = 7;
    return 1;
}

extern "C" void ClearBlockWord(unsigned id)
{
    auto data = playerServices.block(id, 0, nullptr);
    data[5] = data[6] = 0;
}

int ItemSelection::selectAt(int x, int y)
{
    int index = hit(x, y);
    if (index < 0) return 0;
    int place = travelList::place(itemLookup, index);
    if (place < 0) return 0;
    selected = place;
    return 1;
}

void ChapterEvent::draw(LabelEvent* entry)
{
    if (entry->command == 0x9c5) chapterLabel.drawLabel(unsigned(entry));
}

extern "C" unsigned short pointState[4];

void ScenePointTable::apply(unsigned index)
{
    sceneActions->applyPoint(reinterpret_cast<void*>(unsigned(entries) + index * 28 + 8));
}

extern "C" void SaveScenePoint()
{
    sceneActions->readPoint(savedScenePoint);
    pointState[3] = pointState[0];
}

class ModeDialog : public Dialog {
    char gap[0xce4 - sizeof(Dialog)];
    unsigned char accepted;
public:
    void run();
};

void ModeDialog::run()
{
    DoModal();
    if (accepted) scriptBytes[0] = 3;
}

void InputWindow::Handle(int x, int y)
{
    if (scriptBytes[0] != 1) forward(x, y);
}

void* ArchivePath::openReadOnly() { return packReader->open(this, 0); }

RecordBuffer* RecordBuffer::initialize()
{
    memory = allocateRecord(2048);
    index = -1;
    count = 0;
    return this;
}

extern "C" unsigned long sceneWorkspace[32];
extern "C" void ClearSceneWorkspace() { __stosd(sceneWorkspace, 0, 32); }

extern "C" void AdvanceSceneProgress(unsigned amount)
{
    sceneGauge->advance(amount);
}

extern "C" float componentRange;
struct ScaledValues {
    char reserved[0x93c];
    float third;
    void SetThird(short);
};
void ScaledValues::SetThird(short value) { third = value / componentRange; }
