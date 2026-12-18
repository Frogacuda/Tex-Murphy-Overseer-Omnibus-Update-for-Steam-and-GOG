struct LabelMetrics {
    int measure(char*);
    void draw(Canvas*,int,int,char*);
};
struct ShortLabel {
    char prefix[0x138];
    int count;
    void draw(Canvas*);
    struct Row { TextWindow* window; int index; char reserved[2]; unsigned char flags; };
    void set(Row*);
};
void ShortLabel::draw(Canvas* screen)
{
    if (count<=1) return;
    char label[100];
    gameResources->GetString(28,label,sizeof(label));
    unsigned color;
    screen->operations->color(screen,&color,255,0,0);
    auto* metrics=reinterpret_cast<LabelMetrics*>(this);
    metrics->draw(screen,190-metrics->measure(label),225,label);
}
void ShortLabel::set(Row* row)
{
    char label[25];
    gameResources->GetString(8000+row->index,label,sizeof(label));
    auto* window=row->window;
    window->operations->setText(window,label,0);
    row->flags|=1;
}
