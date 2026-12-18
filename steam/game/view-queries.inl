struct ViewQueries {
    unsigned char prefix[0x154];
    int first, second;
    int firstValue();
    int secondValue();
    int depth();
    int limit();
    int available();
    int passThrough(int);
};

int ViewQueries::firstValue() { return first; }
int ViewQueries::secondValue() { return second; }
int ViewQueries::depth() { return 8; }
int ViewQueries::limit() { return 512; }
int ViewQueries::available() { return 1; }
int ViewQueries::passThrough(int value) { return value; }

struct SceneVectorQuery {
    unsigned char prefix[0x3078];
    int components[3];
    int x();
    int y();
    int z();
};

int SceneVectorQuery::x() { return components[0]; }
int SceneVectorQuery::y() { return components[1]; }
int SceneVectorQuery::z() { return components[2]; }

struct IdentityInit {
    IdentityInit* initialize();
};

IdentityInit* IdentityInit::initialize() { return this; }
