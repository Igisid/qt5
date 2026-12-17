// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include <QtCore/QVariant.h>
#include <QtCore/QMetaType/QMetaType.h>
#include <QtCore/QMetaType/QMetaTypeId.h>
#include <QtCore/QByteArray.h>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

QT_BEGIN_NAMESPACE

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) \
    do { \
        std::cout << "  Test: " #name << " ... "; \
        try { name(); std::cout << "PASSED\n"; ++tests_passed; } \
        catch (const char* msg) { std::cout << "FAILED: " << msg << "\n"; ++tests_failed; } \
        catch (const std::string &msg) { std::cout << "FAILED: " << msg << "\n"; ++tests_failed; } \
        catch (...) { std::cout << "FAILED: unknown exception\n"; ++tests_failed; } \
    } while (0)

#define ASSERT(cond, msg) \
    do { if (!(cond)) throw msg; } while (0)

#define ASSERT_EQ(a, b) \
    do { if ((a) != (b)) throw "assertion failed: " #a " == " #b; } while (0)

#define ASSERT_NE(a, b) \
    do { if ((a) == (b)) throw "assertion failed: " #a " != " #b; } while (0)

#define ASSERT_TRUE(x) ASSERT((x), "assertion failed: " #x)
#define ASSERT_FALSE(x) ASSERT(!(x), "assertion failed: !" #x)

// ============================================================================
// Test types
// ============================================================================

// Trivially copyable aggregate (no user-provided special members).
struct TrivialValue {
    int number;
    bool operator==(const TrivialValue &other) const { return number == other.number; }
};

// Copyable, non-default-constructible, trivially copyable special members.
struct NoDefaultValue {
    int number;
    explicit NoDefaultValue(int n) : number(n) {}
    bool operator==(const NoDefaultValue &other) const { return number == other.number; }
};

// Non-trivial type with observable constructors/destructor and heap storage
// inside std::string (so a bytewise copy would be incorrect).
struct TrackedValue {
    static int constructed;
    static int copies;
    static int moves;
    static int destructions;

    int number;
    std::string text;

    TrackedValue() : number(0), text("default") { ++constructed; }
    explicit TrackedValue(int n) : number(n), text("v") { ++constructed; }

    TrackedValue(const TrackedValue &other)
        : number(other.number), text(other.text)
    {
        ++copies;
    }

    TrackedValue(TrackedValue &&other) noexcept
        : number(other.number), text(std::move(other.text))
    {
        other.number = -1;
        ++moves;
    }

    ~TrackedValue() { ++destructions; }

    bool operator==(const TrackedValue &other) const
    {
        return number == other.number && text == other.text;
    }

    static void reset()
    {
        constructed = copies = moves = destructions = 0;
    }
};

int TrackedValue::constructed = 0;
int TrackedValue::copies = 0;
int TrackedValue::moves = 0;
int TrackedValue::destructions = 0;

struct alignas(128) OverAlignedValue {
    alignas(128) unsigned char payload[128];
    int marker;

    OverAlignedValue() : marker(7)
    {
        std::memset(payload, 0x5a, sizeof(payload));
    }

    explicit OverAlignedValue(int m) : marker(m)
    {
        std::memset(payload, 0x5a, sizeof(payload));
    }

    OverAlignedValue(const OverAlignedValue &other) : marker(other.marker)
    {
        std::memcpy(payload, other.payload, sizeof(payload));
    }

    OverAlignedValue(OverAlignedValue &&other) noexcept : marker(other.marker)
    {
        std::memcpy(payload, other.payload, sizeof(payload));
        other.marker = -1;
    }

    ~OverAlignedValue() { marker = 0; }

    bool operator==(const OverAlignedValue &other) const
    {
        return marker == other.marker
            && std::memcmp(payload, other.payload, sizeof(payload)) == 0;
    }
};

struct MoveOnlyValue {
    int value;
    explicit MoveOnlyValue(int v) : value(v) {}
    MoveOnlyValue(const MoveOnlyValue &) = delete;
    MoveOnlyValue &operator=(const MoveOnlyValue &) = delete;
    MoveOnlyValue(MoveOnlyValue &&other) noexcept : value(other.value) { other.value = -1; }
    bool operator==(const MoveOnlyValue &other) const { return value == other.value; }
};

struct NoEqualityValue {
    int value;
    NoEqualityValue() : value(0) {}
    explicit NoEqualityValue(int v) : value(v) {}
};

Q_DECLARE_METATYPE_CUSTOM(TrackedValue)
Q_DECLARE_METATYPE_CUSTOM(OverAlignedValue)

// Compile-time API checks matching Qt 6's deleted constructors.
static_assert(std::is_constructible_v<QVariant, int>);
static_assert(std::is_constructible_v<QVariant, bool>);
static_assert(std::is_constructible_v<QVariant, QMetaType>);
static_assert(!std::is_constructible_v<QVariant, void *>);
static_assert(!std::is_constructible_v<QVariant, int *>);
static_assert(!std::is_constructible_v<QVariant, QMetaType::Type>);
static_assert(!std::is_constructible_v<QVariant, const char *>);

// QVariant::fromValue only accepts copy-constructible, destructible types;
// move-only types must be rejected by SFINAE (as in Qt).
template <typename T, typename = void>
struct CanFromValue : std::false_type {};
template <typename T>
struct CanFromValue<T, std::void_t<decltype(QVariant::fromValue(std::declval<T>()))>>
    : std::true_type {};
static_assert(CanFromValue<int>::value);
static_assert(CanFromValue<const int &>::value);
static_assert(!CanFromValue<MoveOnlyValue &>::value);
static_assert(!CanFromValue<MoveOnlyValue &&>::value);
static_assert(!CanFromValue<const MoveOnlyValue &>::value);


// ============================================================================
// Tests
// ============================================================================

static void test_default_and_invalid()
{
    QVariant v;
    ASSERT_FALSE(v.isValid());
    ASSERT_TRUE(v.isNull());
    ASSERT_EQ(v.typeId(), 0);
    ASSERT_EQ(v.userType(), 0);
    ASSERT_EQ(v.metaType().id(), 0);
    ASSERT_FALSE(v.metaType().isValid());
    ASSERT_TRUE(v.constData() != nullptr);
    ASSERT_TRUE(v.data() != nullptr);
    ASSERT_TRUE(v.isDetached());
    ASSERT_TRUE(v == QVariant());
    ASSERT_FALSE(v != QVariant());
}

static void test_primitive_constructors()
{
    QVariant vb(true);
    ASSERT_TRUE(vb.isValid());
    ASSERT_EQ(vb.typeId(), int(QMetaType::Bool));
    ASSERT_TRUE(vb.value<bool>());
    ASSERT_FALSE(vb.isNull());

    QVariant vi(-42);
    ASSERT_EQ(vi.typeId(), int(QMetaType::Int));
    ASSERT_EQ(vi.value<int>(), -42);
    ASSERT_EQ(*static_cast<const int *>(vi.constData()), -42);
    ASSERT_FALSE(vi.isNull());

    QVariant vzero(0);
    ASSERT_FALSE(vzero.isNull()); // numeric zero is not a null variant in Qt 6

    QVariant vu(4000000000u);
    ASSERT_EQ(vu.typeId(), int(QMetaType::UInt));
    ASSERT_EQ(vu.value<unsigned int>(), 4000000000u);

    QVariant vll(-9000000000000LL);
    ASSERT_EQ(vll.typeId(), int(QMetaType::LongLong));
    ASSERT_EQ(vll.value<qlonglong>(), -9000000000000LL);

    QVariant vull(18000000000000000000ULL);
    ASSERT_EQ(vull.typeId(), int(QMetaType::ULongLong));
    ASSERT_EQ(vull.value<qulonglong>(), 18000000000000000000ULL);

    QVariant vf(1.25f);
    ASSERT_EQ(vf.typeId(), int(QMetaType::Float));
    ASSERT_EQ(vf.value<float>(), 1.25f);

    QVariant vd(-2.5);
    ASSERT_EQ(vd.typeId(), int(QMetaType::Double));
    ASSERT_EQ(vd.value<double>(), -2.5);
    ASSERT_FALSE(QVariant(0.0).isNull());
}

static void test_platform_integer_and_char_support()
{
    // long / unsigned long have built-in QMetaType IDs but no QVariant
    // constructor in Qt 6; they are stored through fromValue<T>().
    long l = -123456789L;
    QVariant vl = QVariant::fromValue<long>(l);
    ASSERT_TRUE(vl.isValid());
    ASSERT_EQ(vl.typeId(), int(QMetaType::Long));
    ASSERT_EQ(vl.value<long>(), l);
    ASSERT_EQ(vl.metaType().sizeOf(), qsizetype(sizeof(long)));
    ASSERT_EQ(vl.metaType().alignOf(), qsizetype(alignof(long)));

    unsigned long ul = 123456789UL;
    QVariant vul = QVariant::fromValue<unsigned long>(ul);
    ASSERT_TRUE(vul.isValid());
    ASSERT_EQ(vul.typeId(), int(QMetaType::ULong));
    ASSERT_EQ(vul.value<unsigned long>(), ul);

    QVariant vc = QVariant::fromValue<char>('a');
    ASSERT_TRUE(vc.isValid());
    ASSERT_EQ(vc.typeId(), int(QMetaType::Char));
    ASSERT_EQ(vc.value<char>(), 'a');
    ASSERT_EQ(vc.metaType().sizeOf(), qsizetype(1));

    QVariant vs = QVariant::fromValue<short>(static_cast<short>(-7));
    ASSERT_TRUE(vs.isValid());
    ASSERT_EQ(vs.typeId(), int(QMetaType::Short));
    ASSERT_EQ(vs.value<short>(), static_cast<short>(-7));

    QVariant vus = QVariant::fromValue<unsigned short>(static_cast<unsigned short>(7));
    ASSERT_EQ(vus.typeId(), int(QMetaType::UShort));
    ASSERT_EQ(vus.value<unsigned short>(), static_cast<unsigned short>(7));

    QVariant vsc = QVariant::fromValue<signed char>(static_cast<signed char>(-3));
    ASSERT_EQ(vsc.typeId(), int(QMetaType::SChar));
    ASSERT_EQ(vsc.value<signed char>(), static_cast<signed char>(-3));

    QVariant vuc = QVariant::fromValue<unsigned char>(static_cast<unsigned char>(250));
    ASSERT_EQ(vuc.typeId(), int(QMetaType::UChar));
    ASSERT_EQ(vuc.value<unsigned char>(), static_cast<unsigned char>(250));

    QVariant v16 = QVariant::fromValue<char16_t>(u'A');
    ASSERT_EQ(v16.typeId(), int(QMetaType::Char16));
    ASSERT_EQ(v16.value<char16_t>(), u'A');

    QVariant v32 = QVariant::fromValue<char32_t>(U'B');
    ASSERT_EQ(v32.typeId(), int(QMetaType::Char32));
    ASSERT_EQ(v32.value<char32_t>(), U'B');
}

static void test_copy_move_and_assignment()
{
    QVariant original(123);
    QVariant copy(original);
    ASSERT_TRUE(copy.isValid());
    ASSERT_EQ(copy.value<int>(), 123);
    ASSERT_NE(copy.constData(), original.constData());

    get<int>(original) = 456;
    ASSERT_EQ(copy.value<int>(), 123);
    ASSERT_TRUE(original != copy);

    QVariant assigned;
    assigned = original;
    ASSERT_EQ(assigned.value<int>(), 456);
    ASSERT_NE(assigned.constData(), original.constData());

    // Self-assignment must not destroy the handle.
    QVariant &assignedRef = assigned;
    assigned = assignedRef;
    ASSERT_TRUE(assigned.isValid());
    ASSERT_EQ(assigned.value<int>(), 456);

    QVariant moved(std::move(original));
    ASSERT_TRUE(moved.isValid());
    ASSERT_EQ(moved.value<int>(), 456);
    ASSERT_FALSE(original.isValid());
    ASSERT_TRUE(original.isNull());
    ASSERT_EQ(original.typeId(), 0);
    ASSERT_TRUE(original.constData() != nullptr);

    // Moved-from variants remain safe to use and assign to.
    original = QVariant(78);
    ASSERT_EQ(original.value<int>(), 78);

    QVariant moveAssigned(9);
    moveAssigned = std::move(moved);
    ASSERT_EQ(moveAssigned.value<int>(), 456);
    ASSERT_FALSE(moved.isValid());

    QVariant &moveAssignedRef = moveAssigned;
    moveAssigned = std::move(moveAssignedRef);
    ASSERT_TRUE(moveAssigned.isValid());
    ASSERT_EQ(moveAssigned.value<int>(), 456);
}

static void test_qbytearray_variant()
{
    QByteArray bytes("hello");
    QVariant copyCtor(bytes);
    ASSERT_TRUE(copyCtor.isValid());
    ASSERT_FALSE(copyCtor.isNull());
    ASSERT_EQ(copyCtor.typeId(), int(QMetaType::QByteArray));
    const QByteArray *p = get_if<QByteArray>(&copyCtor);
    ASSERT_TRUE(p != nullptr);
    ASSERT_EQ(p->size(), qsizetype(5));
    ASSERT_TRUE(*p == QByteArray("hello"));

    // The stored value is a copy, not a reference/shallow byte copy.
    bytes.append("!");
    ASSERT_TRUE(get<QByteArray>(copyCtor) == QByteArray("hello"));

    QByteArray moveSource("moved");
    QVariant moveCtor(std::move(moveSource));
    ASSERT_TRUE(moveCtor.isValid());
    ASSERT_TRUE(moveSource.isEmpty());
    ASSERT_TRUE(get<QByteArray>(moveCtor) == QByteArray("moved"));

    QVariant fromValue = QVariant::fromValue(QByteArray("fromValue"));
    ASSERT_TRUE(fromValue.isValid());
    ASSERT_TRUE(fromValue == QVariant(QByteArray("fromValue")));
    ASSERT_TRUE(fromValue != QVariant(QByteArray("other")));

    QVariant cloned = copyCtor;
    get<QByteArray>(cloned).append(" world");
    ASSERT_TRUE(get<QByteArray>(cloned) == QByteArray("hello world"));
    ASSERT_TRUE(get<QByteArray>(copyCtor) == QByteArray("hello"));

    QVariant empty(QByteArray{});
    ASSERT_TRUE(empty.isValid());
    ASSERT_FALSE(empty.isNull());
    ASSERT_EQ(empty.typeId(), int(QMetaType::QByteArray));
    QByteArray value = empty.value<QByteArray>();
    ASSERT_TRUE(value.isEmpty());

    QByteArray &mutableBytes = get<QByteArray>(copyCtor);
    mutableBytes.append(" Qt");
    ASSERT_TRUE(get<QByteArray>(copyCtor) == QByteArray("hello Qt"));
}

static void test_trivial_custom_type()
{
    QMetaType mt = QMetaType::fromType<TrivialValue>();
    ASSERT_TRUE(mt.isValid());

    QVariant defaulted(mt);
    ASSERT_TRUE(defaulted.isValid());
    ASSERT_TRUE(defaulted.isNull());
    ASSERT_EQ(defaulted.typeId(), mt.id());
    ASSERT_EQ(get<TrivialValue>(defaulted).number, 0);

    QVariant v = QVariant::fromValue(TrivialValue{42});
    ASSERT_TRUE(v.isValid());
    ASSERT_FALSE(v.isNull());
    ASSERT_EQ(v.typeId(), mt.id());
    ASSERT_EQ(v.value<TrivialValue>().number, 42);
    ASSERT_TRUE(v == QVariant::fromValue(TrivialValue{42}));
    ASSERT_TRUE(v != QVariant::fromValue(TrivialValue{43}));

    QVariant copy = v;
    ASSERT_NE(copy.constData(), v.constData());
    get<TrivialValue>(copy).number = 7;
    ASSERT_EQ(get<TrivialValue>(v).number, 42);
}

static void test_nontrivial_type_counters()
{
    ASSERT_TRUE(std::string(QMetaType::fromType<TrackedValue>().name())
                == "TrackedValue");
    ASSERT_TRUE(QMetaType::fromType<TrackedValue>().isValid());

    TrackedValue::reset();
    {
        TrackedValue source(42);
        ASSERT_EQ(TrackedValue::constructed, 1);

        QVariant v = QVariant::fromValue(source);
        ASSERT_TRUE(v.isValid());
        ASSERT_EQ(v.typeId(), QMetaType::fromType<TrackedValue>().id());
        ASSERT_EQ(TrackedValue::copies, 1);
        ASSERT_EQ(TrackedValue::moves, 0);
        ASSERT_EQ(get<TrackedValue>(v).number, 42);
        ASSERT_EQ(get<TrackedValue>(v).text, std::string("v"));

        QVariant clone = v;
        ASSERT_EQ(TrackedValue::copies, 2);
        ASSERT_NE(clone.constData(), v.constData());

        get<TrackedValue>(v).number = 99;
        get<TrackedValue>(v).text = "changed";
        ASSERT_EQ(get<TrackedValue>(clone).number, 42);
        ASSERT_EQ(get<TrackedValue>(clone).text, std::string("v"));
        ASSERT_TRUE(v != clone);

        QVariant assigned;
        assigned = v;
        ASSERT_EQ(TrackedValue::copies, 3);
        ASSERT_TRUE(assigned == v);

        QVariant moved = std::move(v);
        ASSERT_EQ(TrackedValue::moves, 0);
        ASSERT_FALSE(v.isValid());
        ASSERT_TRUE(moved.isValid());
        ASSERT_TRUE(moved == assigned);

        moved.clear();
        ASSERT_EQ(TrackedValue::destructions, 1);
        ASSERT_FALSE(moved.isValid());
        ASSERT_TRUE(assigned.isValid());
    }
    ASSERT_EQ(TrackedValue::destructions,
              TrackedValue::constructed + TrackedValue::copies + TrackedValue::moves);

    // Moving into a QVariant must invoke the move constructor and leave the
    // source in its moved-from state.
    TrackedValue::reset();
    {
        TrackedValue source(7);
        QVariant v = QVariant::fromValue(std::move(source));
        ASSERT_EQ(TrackedValue::constructed, 1);
        ASSERT_EQ(TrackedValue::moves, 1);
        ASSERT_EQ(TrackedValue::copies, 0);
        ASSERT_EQ(source.number, -1);
        ASSERT_EQ(get<TrackedValue>(v).number, 7);
        ASSERT_EQ(get<TrackedValue>(v).text, std::string("v"));

        QVariant clone = v;
        ASSERT_EQ(TrackedValue::copies, 1);
        ASSERT_EQ(TrackedValue::destructions, 0);
        v.clear();
        ASSERT_EQ(TrackedValue::destructions, 1);
        ASSERT_EQ(get<TrackedValue>(clone).number, 7);
    }
    ASSERT_EQ(TrackedValue::destructions,
              TrackedValue::constructed + TrackedValue::copies + TrackedValue::moves);

    // A const rvalue must be copied, never moved from.
    TrackedValue::reset();
    {
        const TrackedValue source(5);
        QVariant v = QVariant::fromValue(std::move(source));
        ASSERT_EQ(TrackedValue::constructed, 1);
        ASSERT_EQ(TrackedValue::copies, 1);
        ASSERT_EQ(TrackedValue::moves, 0);
        ASSERT_EQ(source.number, 5);
        ASSERT_EQ(get<TrackedValue>(v).number, 5);
    }
    ASSERT_EQ(TrackedValue::destructions,
              TrackedValue::constructed + TrackedValue::copies + TrackedValue::moves);

    // Default-constructed typed null through QMetaType uses the default ctor.
    TrackedValue::reset();
    {
        QMetaType mt = QMetaType::fromType<TrackedValue>();
        QVariant v(mt);
        ASSERT_TRUE(v.isValid());
        ASSERT_TRUE(v.isNull());
        ASSERT_EQ(TrackedValue::constructed, 1);

        QVariant cloned = v;
        ASSERT_TRUE(cloned.isValid());
        ASSERT_TRUE(cloned.isNull());
        ASSERT_EQ(TrackedValue::copies, 1);

        // get<T>() goes through data(), which clears the null flag on v but
        // must not affect the already-created clone.
        ASSERT_EQ(get<TrackedValue>(v).number, 0);
        ASSERT_EQ(get<TrackedValue>(v).text, std::string("default"));
        ASSERT_FALSE(v.isNull());
        ASSERT_TRUE(cloned.isNull());
    }
    ASSERT_EQ(TrackedValue::destructions,
              TrackedValue::constructed + TrackedValue::copies + TrackedValue::moves);
}

static void test_over_aligned_type()
{
    QMetaType mt = QMetaType::fromType<OverAlignedValue>();
    ASSERT_TRUE(mt.isValid());
    ASSERT_EQ(mt.sizeOf(), qsizetype(sizeof(OverAlignedValue)));
    ASSERT_EQ(mt.alignOf(), qsizetype(alignof(OverAlignedValue)));
    ASSERT_EQ(mt.alignOf(), qsizetype(128));

    OverAlignedValue source(77);
    QVariant v = QVariant::fromValue(source);
    ASSERT_TRUE(v.isValid());
    OverAlignedValue *ptr = get_if<OverAlignedValue>(&v);
    ASSERT_TRUE(ptr != nullptr);
    ASSERT_EQ(reinterpret_cast<uintptr_t>(ptr) % alignof(OverAlignedValue), uintptr_t(0));
    ASSERT_EQ(ptr->marker, 77);

    QVariant copy = v;
    OverAlignedValue *copyPtr = get_if<OverAlignedValue>(&copy);
    ASSERT_TRUE(copyPtr != nullptr);
    ASSERT_NE(copyPtr, ptr);
    ASSERT_EQ(reinterpret_cast<uintptr_t>(copyPtr) % alignof(OverAlignedValue), uintptr_t(0));
    ASSERT_TRUE(*copyPtr == *ptr);

    get<OverAlignedValue>(v).marker = 88;
    ASSERT_EQ(copyPtr->marker, 77);
    ASSERT_TRUE(v != copy);
}

static void test_non_default_and_non_copyable_types()
{
    QMetaType noDefault = QMetaType::fromType<NoDefaultValue>();
    ASSERT_TRUE(noDefault.isValid());
    ASSERT_FALSE(noDefault.isDefaultConstructible());
    ASSERT_TRUE(noDefault.isCopyConstructible());
    ASSERT_TRUE(noDefault.isDestructible());

    // Constructing without a source value must fail, since T() does not exist.
    QVariant invalid(noDefault);
    ASSERT_FALSE(invalid.isValid());
    ASSERT_TRUE(invalid.isNull());

    NoDefaultValue source(33);
    QVariant copied = QVariant::fromMetaType(noDefault, &source);
    ASSERT_TRUE(copied.isValid());
    ASSERT_FALSE(copied.isNull());
    ASSERT_EQ(get<NoDefaultValue>(copied).number, 33);

    QVariant moved = QVariant::fromValue(NoDefaultValue(44));
    ASSERT_TRUE(moved.isValid());
    ASSERT_EQ(get<NoDefaultValue>(moved).number, 44);
    ASSERT_TRUE(moved == QVariant::fromValue(NoDefaultValue(44)));

    QMetaType moveOnly = QMetaType::fromType<MoveOnlyValue>();
    ASSERT_TRUE(moveOnly.isValid());
    ASSERT_FALSE(moveOnly.isCopyConstructible());
    ASSERT_TRUE(moveOnly.isMoveConstructible());
    ASSERT_TRUE(moveOnly.isDestructible());

    MoveOnlyValue moveOnlyValue(5);
    QVariant rejected = QVariant::fromMetaType(moveOnly, &moveOnlyValue);
    ASSERT_FALSE(rejected.isValid());
    ASSERT_TRUE(rejected.isNull());
}

static void test_equality_comparability_absent()
{
    QMetaType mt = QMetaType::fromType<NoEqualityValue>();
    ASSERT_TRUE(mt.isValid());
    ASSERT_FALSE(mt.isEqualityComparable());

    QVariant a = QVariant::fromValue(NoEqualityValue(1));
    QVariant b = QVariant::fromValue(NoEqualityValue(1));
    ASSERT_TRUE(a.isValid());
    ASSERT_TRUE(b.isValid());
    ASSERT_FALSE(a == b);
    ASSERT_FALSE(a == a); // QMetaType has no equality callback to answer true
    ASSERT_TRUE(a != b);
}

static void test_null_semantics()
{
    QVariant invalid;
    ASSERT_TRUE(invalid.isNull());
    ASSERT_FALSE(invalid.isValid());

    QVariant typedNull{QMetaType(QMetaType::Int)};
    ASSERT_TRUE(typedNull.isValid());
    ASSERT_TRUE(typedNull.isNull());
    ASSERT_EQ(typedNull.typeId(), int(QMetaType::Int));
    ASSERT_EQ(*static_cast<const int *>(typedNull.constData()), 0);

    QVariant fromFactory = QVariant::fromMetaType(QMetaType(QMetaType::Int));
    ASSERT_TRUE(fromFactory.isValid());
    ASSERT_TRUE(fromFactory.isNull());
    ASSERT_EQ(fromFactory.value<int>(), 0);

    // Supplying a non-null copy pointer clears null even for value zero.
    int zero = 0;
    QVariant copiedZero(QMetaType(QMetaType::Int), &zero);
    ASSERT_TRUE(copiedZero.isValid());
    ASSERT_FALSE(copiedZero.isNull());
    ASSERT_EQ(copiedZero.value<int>(), 0);

    QVariant typedNullDouble{QMetaType(QMetaType::Double)};
    ASSERT_TRUE(typedNullDouble.isNull());
    typedNullDouble.data();
    ASSERT_FALSE(typedNullDouble.isNull());
    ASSERT_EQ(typedNullDouble.value<double>(), 0.0);

    QVariant nullPtr = QVariant::fromValue<void *>(nullptr);
    ASSERT_TRUE(nullPtr.isValid());
    ASSERT_TRUE(nullPtr.isNull());
    ASSERT_EQ(nullPtr.typeId(), int(QMetaType::VoidStar));

    int pointee = 0;
    QVariant nonNullPtr = QVariant::fromValue<void *>(&pointee);
    ASSERT_TRUE(nonNullPtr.isValid());
    ASSERT_FALSE(nonNullPtr.isNull());
    ASSERT_TRUE(get_if<void *>(&nonNullPtr) != nullptr);
    ASSERT_TRUE(*get_if<void *>(&nonNullPtr) == static_cast<void *>(&pointee));

    QVariant intPtrNull = QVariant::fromValue<int *>(nullptr);
    ASSERT_TRUE(intPtrNull.isValid());
    ASSERT_TRUE(intPtrNull.isNull());
    QVariant intPtr = QVariant::fromValue<int *>(&pointee);
    ASSERT_TRUE(intPtr.isValid());
    ASSERT_FALSE(intPtr.isNull());
    ASSERT_TRUE(intPtr == QVariant::fromValue<int *>(&pointee));
    ASSERT_TRUE(intPtr != intPtrNull);

    QVariant nullptrVariant = QVariant::fromValue(nullptr);
    ASSERT_TRUE(nullptrVariant.isValid());
    ASSERT_TRUE(nullptrVariant.isNull());
    ASSERT_EQ(nullptrVariant.typeId(), int(QMetaType::Nullptr));

    QVariant nullptrExplicit = QVariant::fromValue<std::nullptr_t>(nullptr);
    ASSERT_TRUE(nullptrExplicit.isValid());
    ASSERT_TRUE(nullptrExplicit.isNull());
    ASSERT_EQ(nullptrExplicit.typeId(), int(QMetaType::Nullptr));

    QVariant monostateVariant = QVariant::fromValue(std::monostate{});
    ASSERT_FALSE(monostateVariant.isValid());
    ASSERT_TRUE(monostateVariant.isNull());

    QVariant v(5);
    ASSERT_FALSE(v.isNull());
    v.clear();
    ASSERT_FALSE(v.isValid());
    ASSERT_TRUE(v.isNull());
    ASSERT_EQ(v.typeId(), 0);
    ASSERT_TRUE(v.constData() != nullptr);

    // Write through data() on a typed null variant and verify it becomes valid
    // and non-null while retaining its type.
    QVariant writable{QMetaType(QMetaType::Int)};
    int *raw = static_cast<int *>(writable.data());
    ASSERT_TRUE(raw != nullptr);
    ASSERT_FALSE(writable.isNull());
    *raw = 17;
    ASSERT_EQ(writable.value<int>(), 17);
}

static void test_data_and_detach()
{
    QVariant v(10);
    ASSERT_TRUE(v.isDetached());
    void *raw = v.data();
    ASSERT_EQ(raw, const_cast<void *>(v.constData()));
    *static_cast<int *>(raw) = 20;
    ASSERT_EQ(v.value<int>(), 20);

    QVariant copy = v;
    ASSERT_TRUE(copy.isDetached());
    ASSERT_TRUE(v.isDetached());
    copy.detach();
    ASSERT_TRUE(copy.isDetached());
    ASSERT_TRUE(copy == v);
    ASSERT_NE(copy.constData(), v.constData());

    QVariant invalid;
    ASSERT_TRUE(invalid.isDetached());
    invalid.detach();
    ASSERT_TRUE(invalid.isDetached());
    ASSERT_TRUE(invalid.data() != nullptr);
    ASSERT_TRUE(invalid.constData() != nullptr);
}

static void test_equality_and_numeric_promotion()
{
    ASSERT_TRUE(QVariant() == QVariant());
    ASSERT_FALSE(QVariant() == QVariant(0));
    ASSERT_TRUE(QVariant() != QVariant(0));

    ASSERT_TRUE(QVariant(5) == QVariant(5));
    ASSERT_FALSE(QVariant(5) == QVariant(6));

    ASSERT_TRUE(QVariant(1) == QVariant(1.0));
    ASSERT_TRUE(QVariant(1.0) == QVariant(1));
    ASSERT_TRUE(QVariant(1) == QVariant(1LL));
    ASSERT_TRUE(QVariant(2u) == QVariant::fromValue<unsigned long>(2UL));
    ASSERT_TRUE(QVariant(true) == QVariant(1));
    ASSERT_TRUE(QVariant(1.5f) == QVariant(1.5));
    ASSERT_FALSE(QVariant(1) == QVariant(1.5));
    ASSERT_FALSE(QVariant(1) == QVariant(2.0));

    double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(QVariant(nan) == QVariant(nan));

    double negZero = -0.0;
    double posZero = 0.0;
    ASSERT_TRUE(QVariant(negZero) == QVariant(posZero));

    // Bool participates in numeric comparison; non-numeric types do not.
    ASSERT_TRUE(QVariant(0) == QVariant(false));
    ASSERT_FALSE(QVariant(QByteArray("a")) == QVariant(0));
    ASSERT_FALSE(QVariant(QByteArray("a")) == QVariant(1));
}

static void test_get_and_get_if()
{
    QVariant v(5);
    int *ptr = get_if<int>(&v);
    ASSERT_TRUE(ptr != nullptr);
    ASSERT_EQ(*ptr, 5);
    ASSERT_TRUE(get_if<double>(&v) == nullptr);
    ASSERT_TRUE(get_if<void *>(&v) == nullptr);

    const QVariant &cv = v;
    const int *cptr = get_if<int>(&cv);
    ASSERT_TRUE(cptr != nullptr);
    ASSERT_EQ(*cptr, 5);
    ASSERT_TRUE(get_if<double>(&cv) == nullptr);
    ASSERT_TRUE(get_if<int>(static_cast<QVariant *>(nullptr)) == nullptr);
    ASSERT_TRUE(get_if<int>(static_cast<const QVariant *>(nullptr)) == nullptr);

    get<int>(v) = 42;
    ASSERT_EQ(v.value<int>(), 42);
    const int &ref = get<int>(cv);
    ASSERT_EQ(ref, 42);

    QVariant rv(9);
    int &&rref = get<int>(std::move(rv));
    ASSERT_EQ(rref, 9);
    rref = 11;
    ASSERT_EQ(rv.value<int>(), 11);

    const int &&cref = get<int>(std::move(cv));
    ASSERT_EQ(cref, 42);

    QVariant invalid;
    ASSERT_TRUE(get_if<int>(&invalid) == nullptr);

    // Pointer-to-const lookup matches the underlying non-const pointer type,
    // mirroring Qt's canGetTypeFromVariant.
    int pointee = 3;
    QVariant pv = QVariant::fromValue<void *>(&pointee);
    void **pp = get_if<void *>(&pv);
    ASSERT_TRUE(pp != nullptr);
    ASSERT_TRUE(*pp == static_cast<void *>(&pointee));
    ASSERT_TRUE(get_if<int *>(&pv) == nullptr);
}

static void test_value_access()
{
    QVariant v(42);
    ASSERT_EQ(v.value<int>(), 42);
    // No converter infrastructure: mismatched value<T>() returns T{}.
    ASSERT_EQ(v.value<double>(), 0.0);
    ASSERT_EQ(QVariant().value<int>(), 0);

    QVariant qbaVariant(QByteArray("abc"));
    QByteArray extracted = qbaVariant.value<QByteArray>();
    ASSERT_TRUE(extracted == QByteArray("abc"));
    extracted.append("!");
    ASSERT_TRUE(extracted == QByteArray("abc!"));
    ASSERT_TRUE(qbaVariant.value<QByteArray>() == QByteArray("abc"));

    QVariant source(77);
    QVariant copy = source.value<QVariant>();
    ASSERT_TRUE(copy.isValid());
    ASSERT_EQ(copy.value<int>(), 77);
    get<int>(copy) = 78;
    ASSERT_EQ(source.value<int>(), 77);

    QVariant target = std::move(source).value<QVariant>();
    ASSERT_TRUE(target.isValid());
    ASSERT_EQ(target.value<int>(), 77);
    ASSERT_FALSE(source.isValid());

    QVariant moveInt(5);
    int movedOut = std::move(moveInt).value<int>();
    ASSERT_EQ(movedOut, 5);
}

static void test_conversions()
{
    QVariant v(42);
    ASSERT_TRUE(v.canConvert<int>());
    ASSERT_TRUE(v.canConvert(QMetaType(QMetaType::Int)));
    ASSERT_TRUE(v.canConvert(int(QMetaType::Int)));
    ASSERT_FALSE(v.canConvert<double>());
    ASSERT_FALSE(v.canConvert(QMetaType(QMetaType::Double)));
    ASSERT_FALSE(v.canConvert(QMetaType(QMetaType::UnknownType)));
    ASSERT_FALSE(v.canConvert(QMetaType(QMetaType::QString)));

    ASSERT_TRUE(v.convert(QMetaType(QMetaType::Int)));
    ASSERT_TRUE(v.isValid());
    ASSERT_FALSE(v.isNull());
    ASSERT_EQ(v.typeId(), int(QMetaType::Int));
    ASSERT_EQ(v.value<int>(), 42);

    // Unsupported cross-type conversion fails and replaces the variant with a
    // typed null target variant (matching Qt's failure contract).
    ASSERT_FALSE(v.convert(QMetaType(QMetaType::Double)));
    ASSERT_TRUE(v.isValid());
    ASSERT_TRUE(v.isNull());
    ASSERT_EQ(v.typeId(), int(QMetaType::Double));
    ASSERT_EQ(*static_cast<const double *>(v.constData()), 0.0);

    // Invalid source -> typed null target for valid target type.
    QVariant invalid;
    ASSERT_FALSE(invalid.canConvert<int>());
    ASSERT_FALSE(invalid.convert(QMetaType(QMetaType::Int)));
    ASSERT_TRUE(invalid.isValid());
    ASSERT_TRUE(invalid.isNull());
    ASSERT_EQ(invalid.typeId(), int(QMetaType::Int));

    // Conversion to unknown/unregistered target becomes invalid.
    QVariant unknown(1);
    ASSERT_FALSE(unknown.convert(QMetaType(QMetaType::UnknownType)));
    ASSERT_FALSE(unknown.isValid());
    ASSERT_TRUE(unknown.isNull());
    ASSERT_EQ(unknown.typeId(), 0);

    QVariant strings(1);
    ASSERT_FALSE(strings.convert(QMetaType(QMetaType::QString)));
    ASSERT_FALSE(strings.isValid()); // QString is still an unregistered placeholder
    ASSERT_EQ(strings.typeId(), 0);

    // Same-type convert is supported for registered custom types and QByteArray.
    QVariant qba(QByteArray("x"));
    ASSERT_TRUE(qba.canConvert<QByteArray>());
    ASSERT_TRUE(qba.convert(QMetaType(QMetaType::QByteArray)));
    ASSERT_TRUE(qba.value<QByteArray>() == QByteArray("x"));

    QVariant tracked = QVariant::fromValue(TrackedValue(9));
    QMetaType trackedType = QMetaType::fromType<TrackedValue>();
    ASSERT_TRUE(tracked.canConvert(trackedType));
    ASSERT_TRUE(tracked.canConvert<TrackedValue>());
    ASSERT_TRUE(tracked.convert(trackedType));
    ASSERT_EQ(get<TrackedValue>(tracked).number, 9);
}

static void test_from_meta_type_and_factories()
{
    int value = 55;
    QVariant fromMeta(QMetaType(QMetaType::Int), &value);
    ASSERT_TRUE(fromMeta.isValid());
    ASSERT_FALSE(fromMeta.isNull());
    ASSERT_EQ(fromMeta.value<int>(), 55);
    value = 66;
    ASSERT_EQ(fromMeta.value<int>(), 55); // copied, not referenced

    QVariant factory = QVariant::fromMetaType(QMetaType(QMetaType::Int), &value);
    ASSERT_EQ(factory.value<int>(), 66);

    QVariant unknown(QMetaType(QMetaType::UnknownType), &value);
    ASSERT_FALSE(unknown.isValid());

    QVariant unregistered{QMetaType(QMetaType::QString)};
    ASSERT_FALSE(unregistered.isValid());
    ASSERT_EQ(unregistered.typeId(), 0);

    QVariant copyConstructed = QVariant::copyConstruct(QMetaType(QMetaType::Int), &value);
    ASSERT_TRUE(copyConstructed.isValid());
    ASSERT_EQ(copyConstructed.value<int>(), 66);

    int movable = 77;
    QVariant moveConstructed = QVariant::moveConstruct(QMetaType(QMetaType::Int), &movable);
    ASSERT_TRUE(moveConstructed.isValid());
    ASSERT_EQ(moveConstructed.value<int>(), 77);
    ASSERT_EQ(movable, 77); // int move is a trivial copy
}

static void test_from_value_variant_and_nullptr()
{
    QVariant original(12);
    QVariant copy = QVariant::fromValue(original);
    ASSERT_TRUE(copy.isValid());
    ASSERT_EQ(copy.value<int>(), 12);
    get<int>(copy) = 13;
    ASSERT_EQ(original.value<int>(), 12);
    ASSERT_EQ(copy.metaType().id(), int(QMetaType::Int));

    QVariant moved = QVariant::fromValue(std::move(original));
    ASSERT_TRUE(moved.isValid());
    ASSERT_EQ(moved.value<int>(), 12);
    ASSERT_FALSE(original.isValid());

    QVariant nullVariant = QVariant::fromValue(nullptr);
    ASSERT_TRUE(nullVariant.isValid());
    ASSERT_TRUE(nullVariant.isNull());
    ASSERT_EQ(nullVariant.metaType().id(), int(QMetaType::Nullptr));

    QVariant nullVariant2 = QVariant::fromValue<std::nullptr_t>(nullptr);
    ASSERT_TRUE(nullVariant2.isValid());
    ASSERT_TRUE(nullVariant2.isNull());

    QVariant monostate = QVariant::fromValue(std::monostate{});
    ASSERT_FALSE(monostate.isValid());

    const QVariant constVariant(99);
    QVariant copiedConst = QVariant::fromValue(constVariant);
    ASSERT_EQ(copiedConst.value<int>(), 99);
    QVariant copiedFromConstRvalue = QVariant::fromValue(std::move(constVariant));
    ASSERT_EQ(copiedFromConstRvalue.value<int>(), 99);
    ASSERT_TRUE(constVariant.isValid()); // const rvalue is copied, not moved from
}

static void test_swap_and_set_value()
{
    QVariant a(1);
    QVariant b(QByteArray("two"));
    a.swap(b);
    ASSERT_EQ(a.typeId(), int(QMetaType::QByteArray));
    ASSERT_TRUE(a.value<QByteArray>() == QByteArray("two"));
    ASSERT_EQ(b.value<int>(), 1);

    swap(a, b);
    ASSERT_EQ(a.value<int>(), 1);
    ASSERT_TRUE(b.value<QByteArray>() == QByteArray("two"));

    a.setValue(33);
    ASSERT_EQ(a.typeId(), int(QMetaType::Int));
    ASSERT_EQ(a.value<int>(), 33);

    QByteArray bytes("set");
    a.setValue(bytes);
    ASSERT_EQ(a.typeId(), int(QMetaType::QByteArray));
    ASSERT_TRUE(a.value<QByteArray>() == QByteArray("set"));

    QVariant qv(44);
    a.setValue(qv);
    ASSERT_EQ(a.value<int>(), 44);
    QVariant qv2(55);
    a.setValue(std::move(qv2));
    ASSERT_EQ(a.value<int>(), 55);

    QVariant custom = QVariant::fromValue(TrackedValue(8));
    a.setValue(custom);
    ASSERT_EQ(get<TrackedValue>(a).number, 8);
}

static void test_type_metadata_and_qmetatype_integration()
{
    ASSERT_TRUE(QMetaType::fromType<bool>().isValid());
    ASSERT_EQ(QMetaType::fromType<bool>().id(), int(QMetaType::Bool));
    ASSERT_EQ(QMetaType::fromType<int>().id(), int(QMetaType::Int));
    ASSERT_EQ(QMetaType::fromType<unsigned int>().id(), int(QMetaType::UInt));
    ASSERT_EQ(QMetaType::fromType<qlonglong>().id(), int(QMetaType::LongLong));
    ASSERT_EQ(QMetaType::fromType<qulonglong>().id(), int(QMetaType::ULongLong));
    ASSERT_EQ(QMetaType::fromType<float>().id(), int(QMetaType::Float));
    ASSERT_EQ(QMetaType::fromType<double>().id(), int(QMetaType::Double));
    ASSERT_EQ(QMetaType::fromType<long>().id(), int(QMetaType::Long));
    ASSERT_EQ(QMetaType::fromType<unsigned long>().id(), int(QMetaType::ULong));
    ASSERT_EQ(QMetaType::fromType<char>().id(), int(QMetaType::Char));
    ASSERT_EQ(QMetaType::fromType<short>().id(), int(QMetaType::Short));
    ASSERT_EQ(QMetaType::fromType<unsigned short>().id(), int(QMetaType::UShort));
    ASSERT_EQ(QMetaType::fromType<signed char>().id(), int(QMetaType::SChar));
    ASSERT_EQ(QMetaType::fromType<unsigned char>().id(), int(QMetaType::UChar));
    ASSERT_EQ(QMetaType::fromType<char16_t>().id(), int(QMetaType::Char16));
    ASSERT_EQ(QMetaType::fromType<char32_t>().id(), int(QMetaType::Char32));
    ASSERT_EQ(QMetaType::fromType<std::nullptr_t>().id(), int(QMetaType::Nullptr));

    QMetaType qbaType = QMetaType::fromType<QByteArray>();
    ASSERT_TRUE(qbaType.isValid());
    ASSERT_EQ(qbaType.id(), int(QMetaType::QByteArray));
    ASSERT_TRUE(qbaType.isEqualityComparable());
    ASSERT_TRUE(qbaType.flags().testFlag(QMetaType::NeedsConstruction));
    ASSERT_TRUE(qbaType.flags().testFlag(QMetaType::NeedsDestruction));
    ASSERT_TRUE(qbaType.flags().testFlag(QMetaType::NeedsCopyConstruction));
    ASSERT_TRUE(qbaType.flags().testFlag(QMetaType::NeedsMoveConstruction));
    ASSERT_FALSE(qbaType.flags().testFlag(QMetaType::RelocatableType));
    ASSERT_EQ(qbaType.flags().value, uint16_t(0xC003));

    QMetaType trackedType = QMetaType::fromType<TrackedValue>();
    ASSERT_TRUE(trackedType.isValid());
    ASSERT_TRUE(trackedType.isRegistered());
    ASSERT_TRUE(trackedType.id() >= int(QMetaType::User));
    ASSERT_TRUE(std::string(trackedType.name()) == "TrackedValue");
    ASSERT_TRUE(trackedType.isDefaultConstructible());
    ASSERT_TRUE(trackedType.isCopyConstructible());
    ASSERT_TRUE(trackedType.isMoveConstructible());
    ASSERT_TRUE(trackedType.isDestructible());
    ASSERT_TRUE(trackedType.isEqualityComparable());
    ASSERT_EQ(trackedType.sizeOf(), qsizetype(sizeof(TrackedValue)));
    ASSERT_EQ(trackedType.alignOf(), qsizetype(alignof(TrackedValue)));

    QMetaType overAlignedType = QMetaType::fromType<OverAlignedValue>();
    ASSERT_EQ(overAlignedType.alignOf(), qsizetype(128));
    ASSERT_EQ(overAlignedType.sizeOf(), qsizetype(sizeof(OverAlignedValue)));

    QMetaType qstringType(QMetaType::QString);
    ASSERT_FALSE(qstringType.isValid());
    ASSERT_FALSE(qstringType.isRegistered());
    ASSERT_TRUE(qstringType.name() == nullptr);
    ASSERT_EQ(qstringType.sizeOf(), qsizetype(0));
}

// ============================================================================
// Main
// ============================================================================

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    qmt_init_registry();

    std::cout << "QVariant C++ Integration Tests\n";
    std::cout << "==============================\n\n";

    TEST(test_default_and_invalid);
    TEST(test_primitive_constructors);
    TEST(test_platform_integer_and_char_support);
    TEST(test_copy_move_and_assignment);
    TEST(test_qbytearray_variant);
    TEST(test_trivial_custom_type);
    TEST(test_nontrivial_type_counters);
    TEST(test_over_aligned_type);
    TEST(test_non_default_and_non_copyable_types);
    TEST(test_equality_comparability_absent);
    TEST(test_null_semantics);
    TEST(test_data_and_detach);
    TEST(test_equality_and_numeric_promotion);
    TEST(test_get_and_get_if);
    TEST(test_value_access);
    TEST(test_conversions);
    TEST(test_from_meta_type_and_factories);
    TEST(test_from_value_variant_and_nullptr);
    TEST(test_swap_and_set_value);
    TEST(test_type_metadata_and_qmetatype_integration);

    std::cout << "\n==============================\n";
    std::cout << "Results: " << tests_passed << " passed, "
              << tests_failed << " failed\n";

    return tests_failed > 0 ? 1 : 0;
}

QT_END_NAMESPACE
