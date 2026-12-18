// The two entry points accumulate in different orders. Keep the order of
// each dot product so cancellation rounds the same way on x87.
template<int i, int j, int k, int l>
static __forceinline float dot4(const float* row, const float* column)
{
    return row[i] * column[4*i] + row[j] * column[4*j]
         + row[k] * column[4*k] + row[l] * column[4*l];
}

#pragma optimize("s", on)
CameraMatrix& CameraMatrix::multiply(const CameraMatrix& right)
{
    const auto& left = *this;
    CameraMatrix result;
    result.loadIdentity();
    result.data[ 0] = dot4<1, 0, 2, 3>(left.data + 0, right.data + 0);
    result.data[ 1] = dot4<0, 1, 2, 3>(left.data + 0, right.data + 1);
    result.data[ 2] = dot4<3, 1, 2, 0>(left.data + 0, right.data + 2);
    result.data[ 3] = dot4<3, 1, 2, 0>(left.data + 0, right.data + 3);
    result.data[ 4] = dot4<1, 2, 0, 3>(left.data + 4, right.data + 0);
    result.data[ 5] = dot4<0, 1, 2, 3>(left.data + 4, right.data + 1);
    result.data[ 6] = dot4<1, 2, 0, 3>(left.data + 4, right.data + 2);
    result.data[ 7] = dot4<1, 3, 0, 2>(left.data + 4, right.data + 3);
    result.data[ 8] = dot4<1, 2, 3, 0>(left.data + 8, right.data + 0);
    result.data[ 9] = dot4<1, 0, 2, 3>(left.data + 8, right.data + 1);
    result.data[10] = dot4<1, 2, 3, 0>(left.data + 8, right.data + 2);
    result.data[11] = dot4<1, 3, 0, 2>(left.data + 8, right.data + 3);
    result.data[12] = dot4<2, 3, 0, 1>(left.data + 12, right.data + 0);
    result.data[13] = dot4<0, 1, 2, 3>(left.data + 12, right.data + 1);
    result.data[14] = dot4<2, 3, 0, 1>(left.data + 12, right.data + 2);
    result.data[15] = dot4<3, 1, 0, 2>(left.data + 12, right.data + 3);
    *this = result;
    return *this;
}

extern "C" CameraMatrix* MultiplyMatrices(CameraMatrix* out, const CameraMatrix& left, const CameraMatrix& right)
{
    CameraMatrix result;
    result.loadIdentity();
    result.data[ 0] = dot4<1, 3, 0, 2>(left.data + 0, right.data + 0);
    result.data[ 1] = dot4<2, 1, 3, 0>(left.data + 0, right.data + 1);
    result.data[ 2] = dot4<1, 2, 3, 0>(left.data + 0, right.data + 2);
    result.data[ 3] = dot4<0, 1, 2, 3>(left.data + 0, right.data + 3);
    result.data[ 4] = dot4<1, 3, 0, 2>(left.data + 4, right.data + 0);
    result.data[ 5] = dot4<1, 2, 3, 0>(left.data + 4, right.data + 1);
    result.data[ 6] = dot4<1, 2, 3, 0>(left.data + 4, right.data + 2);
    result.data[ 7] = dot4<0, 1, 2, 3>(left.data + 4, right.data + 3);
    result.data[ 8] = dot4<1, 0, 3, 2>(left.data + 8, right.data + 0);
    result.data[ 9] = dot4<1, 2, 3, 0>(left.data + 8, right.data + 1);
    result.data[10] = dot4<2, 1, 3, 0>(left.data + 8, right.data + 2);
    result.data[11] = dot4<1, 0, 2, 3>(left.data + 8, right.data + 3);
    result.data[12] = dot4<1, 2, 3, 0>(left.data + 12, right.data + 0);
    result.data[13] = dot4<2, 3, 1, 0>(left.data + 12, right.data + 1);
    result.data[14] = dot4<2, 3, 1, 0>(left.data + 12, right.data + 2);
    result.data[15] = dot4<1, 2, 3, 0>(left.data + 12, right.data + 3);
    *out = result;
    return out;
}

#pragma optimize("", on)

CameraMatrix& CameraMatrix::translate(const float* offset)
{
    CameraMatrix t;
    t.loadIdentity();
    t.data[12] = offset[0];
    t.data[13] = offset[1];
    t.data[14] = offset[2];
    multiply(t);
    return *this;
}


CameraMatrix& CameraMatrix::rotateY(float sine, float cosine)
{
    CameraMatrix t;
    t.loadIdentity();
    t.data[0] = t.data[10] = cosine;
    t.data[2] = -sine;
    t.data[8] = sine;
    multiply(t);
    return *this;
}

CameraMatrix& CameraMatrix::scale(float, float, float z)
{
    CameraMatrix t;
    t.loadIdentity();
    // All three retail writes target the same element. Only Z survives.
    t.data[0] = z;
    multiply(t);
    return *this;
}

// Copy the source first. The destination may be the source vector itself.
// Each row retains the addition order used by its original entry point.
struct CameraVector { float x, y, z; };

extern "C" void transformPoint(CameraVector* out, const CameraVector* source, const CameraMatrix& transform)
{
    const CameraVector v = *source;
    const float* m = transform.data;
    out->x = m[4]*v.y + m[8]*v.z + m[0]*v.x + m[12];
    out->y = m[9]*v.z + m[5]*v.y + m[1]*v.x + m[13];
    out->z = m[6]*v.y + m[10]*v.z + m[2]*v.x + m[14];
}

extern "C" void transformDirection(CameraVector* out, const CameraVector* source, const CameraMatrix& transform)
{
    const CameraVector v = *source;
    const float* m = transform.data;
    out->x = m[4]*v.y + m[8]*v.z + m[0]*v.x;
    out->y = m[1]*v.x + m[5]*v.y + m[9]*v.z;
    out->z = m[6]*v.y + m[10]*v.z + m[2]*v.x;
}

extern "C" CameraVector* transformPosition(CameraVector* out, const CameraVector& v, const CameraMatrix& transform)
{
    const float* m = transform.data;
    CameraVector result;
    result.x = m[4]*v.y + m[8]*v.z + m[0]*v.x + m[12];
    result.y = m[5]*v.y + m[9]*v.z + m[1]*v.x + m[13];
    result.z = m[10]*v.z + m[6]*v.y + m[2]*v.x + m[14];
    *out = result;
    return out;
}

extern "C" double vectorDot(const CameraVector& a, const CameraVector& b)
{
    return double(b.y)*a.y + double(b.z)*a.z + double(b.x)*a.x;
}

// Each group starts with a 24-byte header followed by that many records.
// The save format numbers both the group and position from one.
struct GroupCursor {
    struct Entry {
        float data[4];
        float count;
        unsigned reserved;
        __forceinline unsigned nextOffset() const
        {
            return (unsigned(static_cast<__int64>(count)) + 1) * sizeof(Entry);
        }
    };
    int active, groups, position, reserved;
    Entry *first, *current;

    short Save();
    void Restore(short code);
};
static_assert(sizeof(GroupCursor::Entry) == 24);

short GroupCursor::Save()
{
    if (!active) return 0;
    auto address = unsigned(first);
    int group = 0;
    while (group < groups) {
        auto step = reinterpret_cast<Entry*>(address)->nextOffset();
        if (unsigned(current) < address) break;
        ++group;
        address += step;
    }
    return short((unsigned(group) << 8) | (unsigned(position) + 1));
}

void GroupCursor::Restore(short code)
{
    active = code != 0;
    if (!active) return;
    position = (code & 255) - 1;
    int group = (static_cast<unsigned short>(code) >> 8) - 1;
    auto address = unsigned(first);
    for (int i = 0; i < group; ++i)
        address += reinterpret_cast<Entry*>(address)->nextOffset();
    current = reinterpret_cast<Entry*>(address + (position + 1) * sizeof(Entry));
}
