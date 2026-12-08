union CVector3Data {
    double pair[2];
    struct { float x, y, z, w; } c;
};

class CVector3 {
public:
    CVector3() {}
    CVector3(float x, float y, float z) {
        d.c.x = x;
        d.c.y = y;
        d.c.z = z;
    }
    CVector3(const CVector3& o) : d(o.d) {}
    CVector3 operator=(const CVector3& o) {
        d.pair[0] = o.d.pair[0];
        d.pair[1] = o.d.pair[1];
        return *this;
    }
    CVector3 operator*(float s) const { return CVector3(s * d.c.x, s * d.c.y, s * d.c.z); }
    CVector3 operator+(const CVector3& o) const { return CVector3(d.c.x + o.d.c.x, d.c.y + o.d.c.y, d.c.z + o.d.c.z); }
    CVector3 operator-(const CVector3& o) const { return CVector3(d.c.x - o.d.c.x, d.c.y - o.d.c.y, d.c.z - o.d.c.z); }

    CVector3& operator+=(const CVector3& o) {
        d.c.x += o.d.c.x;
        d.c.y += o.d.c.y;
        d.c.z += o.d.c.z;
        return *this;
    }
    CVector3& operator-=(const CVector3& o) {
        d.c.x -= o.d.c.x;
        d.c.y -= o.d.c.y;
        d.c.z -= o.d.c.z;
        return *this;
    }

    CVector3& operator*=(float s) {
        d.c.x = s * d.c.x;
        d.c.y = s * d.c.y;
        d.c.z = s * d.c.z;
        return *this;
    }

    void Set(float x, float y, float z) {
        d.c.x = x;
        d.c.y = y;
        d.c.z = z;
    }

    CVector3Data d;
} __attribute__((aligned(8)));

class CMatrix {
public:
    CVector3 GetRight() const { return *(const CVector3*)m[0]; }
    CVector3 GetFront() const { return *(const CVector3*)m[1]; }
    CVector3 GetUp() const { return *(const CVector3*)m[2]; }
    void SetRight(CVector3);
    void SetFront(CVector3);
    void SetUp(CVector3);

    float m[4][4];
} __attribute__((aligned(16)));

float MathSinf(float);
float MathCosf(float);

void _matrix_rot_yzx(CMatrix& m, long ay, long az, long ax) {
    float y = 6.2831855f * (float)ay / 65536.0f;
    float sy = MathSinf(y);
    float z = 6.2831855f * (float)az / 65536.0f;
    float sz = MathSinf(z);
    float x = 6.2831855f * (float)ax / 65536.0f;
    float sx = MathSinf(x);
    float cy = MathCosf(y);
    float cz = MathCosf(z);
    float cx = MathCosf(x);
    CVector3 right;
    CVector3 front;
    CVector3 up;
    CVector3 newRight;
    CVector3 newFront;
    CVector3 newUp;
    right = m.GetRight();
    front = m.GetFront();
    up = m.GetUp();
    // Statement order (loop13 mAA): up.x and up.y must be loaded before right.y (pre-RA input order, preorder.py).
    newRight.d.c.x = cz * right.d.c.x;
    newUp.d.c.x = cz * up.d.c.x;
    newUp.d.c.y = cz * up.d.c.y;
    newRight.d.c.y = cz * right.d.c.y;
    newRight.d.c.z = cz * right.d.c.z;
    newUp.d.c.z = cz * up.d.c.z;
    CVector3 t1;
    t1.d.c.x = sz * up.d.c.x;
    t1.d.c.y = sz * up.d.c.y;
    t1.d.c.z = sz * up.d.c.z;
    newRight -= t1;
    CVector3 t2;
    t2.d.c.x = sz * right.d.c.x;
    t2.d.c.y = sz * right.d.c.y;
    t2.d.c.z = sz * right.d.c.z;
    newUp += t2;
    CVector3 c;
    c.d.c.x = cx * front.d.c.x;
    c.d.c.y = cx * front.d.c.y;
    c.d.c.z = cx * front.d.c.z;
    CVector3 t3;
    t3.d.c.x = sx * newRight.d.c.x;
    t3.d.c.y = sx * newRight.d.c.y;
    t3.d.c.z = sx * newRight.d.c.z;
    c -= t3;
    // loop13 mAA: t4 = front, then *= sx as compound statements, before `newRight *= cx`. The compound
    // keeps the three products as their own IR statements (a plain `t4.x = sx * front.x` is substituted into the
    // += below), so they are generated in the original's first pre-RA block and the block split (pcode count > 100)
    // falls before `newRight += t4`, as in the original (109 -> 68). Left: the original multiplies sx * front.x
    // (this form gives front.x * sx: 3 lines) and FPR colours (nmap STUCK).
    CVector3 t4;
    t4.d.c.x = front.d.c.x;
    t4.d.c.x *= sx;
    t4.d.c.y = front.d.c.y;
    t4.d.c.y *= sx;
    t4.d.c.z = front.d.c.z;
    t4.d.c.z *= sx;
    newRight *= cx;
    newRight += t4;
    newFront.d.c.x = cy * c.d.c.x;
    newFront.d.c.y = cy * c.d.c.y;
    newFront.d.c.z = cy * c.d.c.z;
    CVector3 t5;
    t5.d.c.x = sy * newUp.d.c.x;
    t5.d.c.y = sy * newUp.d.c.y;
    t5.d.c.z = sy * newUp.d.c.z;
    newFront += t5;
    newUp *= cy;
    CVector3 t6;
    t6.d.c.x = sy * c.d.c.x;
    t6.d.c.y = sy * c.d.c.y;
    t6.d.c.z = sy * c.d.c.z;
    newUp -= t6;
    m.SetRight(newRight);
    m.SetFront(newFront);
    m.SetUp(newUp);
}
