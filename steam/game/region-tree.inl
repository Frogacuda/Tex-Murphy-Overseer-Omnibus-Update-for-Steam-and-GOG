void PoseOwner::origin(CameraVector* result)
{
    if (!result) return;
    CameraVector local{source->local[0], source->local[1], source->local[2]};
    CameraVector world;
    transformPosition(&world, local, *source->matrix());
    *result = world;
}

void RegionTree::release()
{
    if (marks.entries) releaseStorage(marks.entries);
    if (dividers.entries) releaseStorage(dividers.entries);
    if (segments.entries) releaseStorage(segments.entries);
    if (vertices.entries) releaseStorage(vertices.entries);
    if (planes.entries) releaseStorage(planes.entries);
    releaseStorage(auxiliary);
}

int RegionTree::collect(MarkPosition start, unsigned mask, MarkPosition* output)
{
    point = start;
    flags = mask;
    begin = end = output;
    visit(0, 1);
    return int(unsigned(end) - unsigned(begin)) / int(sizeof(MarkPosition));
}

void RegionTree::trim(TreeOwner* owner)
{
    const auto& limits = *owner->limits;
    planes.count = limits.planes;
    vertices.count = limits.vertices;
    segments.count = limits.segments;
    dividers.count = limits.dividers;
    const int keep = limits.marks;
    for (int i = keep; i < marks.count; ++i) {
        unsigned parent = marks.entries[i].parent;
        Links* links;
        if (parent & 0x8000) {
            parent &= 0x7fff;
            if (int(parent) >= keep) continue;
            links = &marks.entries[parent].links;
        } else {
            links = &nodes[parent].links;
        }
        if (links->first == static_cast<unsigned short>(i | 0x8000)) links->first = 0;
        else links->second = 0;
    }
    marks.count = keep;
}

unsigned RegionTree::add(int parent, MarkPosition* position)
{
    unsigned index = marks.count++;
    auto& entry = marks.entries[index];
    entry.links = {};
    entry.position = *position;
    entry.parent = static_cast<unsigned short>(parent);
    return index | 0x8000;
}

void RegionTree::insert(int id, MarkPosition* pointToInsert)
{
    auto& record = marks.entries[id & 0x7fff];
    MarkPosition first, second;
    MarkPosition *left = &first, *right = &second;
    split(pointToInsert, dividers.entries + short(record.position.y), &left, &right);
    if (left) {
        if (record.links.first) insert(short(record.links.first), left);
        else record.links.first = static_cast<unsigned short>(add(id, left));
    }
    if (right) {
        if (record.links.second) insert(short(record.links.second), right);
        else record.links.second = static_cast<unsigned short>(add(id, right));
    }
}

void RegionTree::insertNode(int id, MarkPosition* input)
{
    auto& node = nodes[id];
    MarkPosition first, second;
    MarkPosition *left = &first, *right = &second;
    auto planes = reinterpret_cast<Divider*>(prefix[0x1c/4]);
    split(input, planes + short(node.reserved), &left, &right);
    if (left) {
        short child = short(node.links.first);
        if (child > 0) insertNode(child, left);
        else if (child < 0) insert(child, left);
        else node.links.first = static_cast<unsigned short>(add(id, left));
    }
    if (right) {
        short child = short(node.links.second);
        if (child > 0) insertNode(child, right);
        else if (child < 0) insert(child, right);
        else node.links.second = static_cast<unsigned short>(add(id, right));
    }
}
