#include "Core/Matrix3x3.h"

#include <cmath>

namespace Core
{

namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kEpsilon = 1e-12;
} // namespace

Matrix3x3::Matrix3x3()
    : m_data{ { { 1.0, 0.0, 0.0 },
                { 0.0, 1.0, 0.0 },
                { 0.0, 0.0, 1.0 } } }
{
}

Matrix3x3::Matrix3x3(double m00, double m01, double m02,
                     double m10, double m11, double m12,
                     double m20, double m21, double m22)
    : m_data{ { { m00, m01, m02 },
                { m10, m11, m12 },
                { m20, m21, m22 } } }
{
}

Matrix3x3 Matrix3x3::identity()
{
    return Matrix3x3();
}

Matrix3x3 Matrix3x3::translation(double dx, double dy)
{
    return Matrix3x3(
        1.0, 0.0, dx,
        0.0, 1.0, dy,
        0.0, 0.0, 1.0);
}

Matrix3x3 Matrix3x3::rotation(double angleDegrees)
{
    return rotationRadians(angleDegrees * kPi / 180.0);
}

Matrix3x3 Matrix3x3::rotationRadians(double angleRadians)
{
    const double c = std::cos(angleRadians);
    const double s = std::sin(angleRadians);
    return Matrix3x3(
        c, -s, 0.0,
        s,  c, 0.0,
        0.0, 0.0, 1.0);
}

Matrix3x3 Matrix3x3::scaling(double sx, double sy)
{
    return Matrix3x3(
        sx, 0.0, 0.0,
        0.0, sy, 0.0,
        0.0, 0.0, 1.0);
}

Matrix3x3 Matrix3x3::rotationAround(const QPointF& center, double angleDegrees)
{
    return translation(center.x(), center.y()) *
           rotation(angleDegrees) *
           translation(-center.x(), -center.y());
}

Matrix3x3 Matrix3x3::scalingAround(const QPointF& center, double sx, double sy)
{
    return translation(center.x(), center.y()) *
           scaling(sx, sy) *
           translation(-center.x(), -center.y());
}

double Matrix3x3::at(int row, int col) const
{
    return m_data[static_cast<size_t>(row)][static_cast<size_t>(col)];
}

double& Matrix3x3::at(int row, int col)
{
    return m_data[static_cast<size_t>(row)][static_cast<size_t>(col)];
}

Matrix3x3 Matrix3x3::operator*(const Matrix3x3& rhs) const
{
    Matrix3x3 result(
        0.0, 0.0, 0.0,
        0.0, 0.0, 0.0,
        0.0, 0.0, 0.0);

    for (int r = 0; r < 3; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k)
            {
                sum += at(r, k) * rhs.at(k, c);
            }
            result.at(r, c) = sum;
        }
    }
    return result;
}

QPointF Matrix3x3::map(const QPointF& point) const
{
    const double x = at(0, 0) * point.x() + at(0, 1) * point.y() + at(0, 2);
    const double y = at(1, 0) * point.x() + at(1, 1) * point.y() + at(1, 2);
    const double w = at(2, 0) * point.x() + at(2, 1) * point.y() + at(2, 2);

    if (std::abs(w) > kEpsilon && std::abs(w - 1.0) > kEpsilon)
    {
        return QPointF(x / w, y / w);
    }
    return QPointF(x, y);
}

double Matrix3x3::determinant() const
{
    return at(0, 0) * (at(1, 1) * at(2, 2) - at(1, 2) * at(2, 1)) -
           at(0, 1) * (at(1, 0) * at(2, 2) - at(1, 2) * at(2, 0)) +
           at(0, 2) * (at(1, 0) * at(2, 1) - at(1, 1) * at(2, 0));
}

std::optional<Matrix3x3> Matrix3x3::inverse() const
{
    const double det = determinant();
    if (!std::isfinite(det) || std::abs(det) < kEpsilon)
    {
        return std::nullopt;
    }

    const double invDet = 1.0 / det;
    Matrix3x3 inv(
         (at(1, 1) * at(2, 2) - at(1, 2) * at(2, 1)) * invDet,
        -(at(0, 1) * at(2, 2) - at(0, 2) * at(2, 1)) * invDet,
         (at(0, 1) * at(1, 2) - at(0, 2) * at(1, 1)) * invDet,

        -(at(1, 0) * at(2, 2) - at(1, 2) * at(2, 0)) * invDet,
         (at(0, 0) * at(2, 2) - at(0, 2) * at(2, 0)) * invDet,
        -(at(0, 0) * at(1, 2) - at(0, 2) * at(1, 0)) * invDet,

         (at(1, 0) * at(2, 1) - at(1, 1) * at(2, 0)) * invDet,
        -(at(0, 0) * at(2, 1) - at(0, 1) * at(2, 0)) * invDet,
         (at(0, 0) * at(1, 1) - at(0, 1) * at(1, 0)) * invDet);

    if (!inv.isFinite())
    {
        return std::nullopt;
    }
    return inv;
}

bool Matrix3x3::isFinite() const
{
    for (int r = 0; r < 3; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            if (!std::isfinite(at(r, c)))
            {
                return false;
            }
        }
    }
    return true;
}

QTransform Matrix3x3::toQTransform() const
{
    // QTransform uses row-vector multiplication (transposed compared to column-vector convention)
    return QTransform(
        at(0, 0), at(1, 0), at(2, 0),
        at(0, 1), at(1, 1), at(2, 1),
        at(0, 2), at(1, 2), at(2, 2));
}

} // namespace Core
