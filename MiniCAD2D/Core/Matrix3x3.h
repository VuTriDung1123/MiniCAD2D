#pragma once

#include <QPointF>
#include <QTransform>
#include <array>
#include <optional>

namespace Core
{

class Matrix3x3
{
public:
    Matrix3x3();
    Matrix3x3(double m00, double m01, double m02,
              double m10, double m11, double m12,
              double m20, double m21, double m22);

    static Matrix3x3 identity();
    static Matrix3x3 translation(double dx, double dy);
    static Matrix3x3 rotation(double angleDegrees);
    static Matrix3x3 rotationRadians(double angleRadians);
    static Matrix3x3 scaling(double sx, double sy);
    static Matrix3x3 rotationAround(const QPointF& center, double angleDegrees);
    static Matrix3x3 scalingAround(const QPointF& center, double sx, double sy);

    double at(int row, int col) const;
    double& at(int row, int col);

    Matrix3x3 operator*(const Matrix3x3& rhs) const;
    QPointF map(const QPointF& point) const;

    double determinant() const;
    std::optional<Matrix3x3> inverse() const;
    bool isFinite() const;

    QTransform toQTransform() const;

private:
    std::array<std::array<double, 3>, 3> m_data;
};

} // namespace Core
