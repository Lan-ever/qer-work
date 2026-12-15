#include "model/Score.h"

#include "common/Exceptions.h"

#include <cmath>

namespace {

void validate(double value, const std::string& studentNo)
{
    if (!std::isfinite(value) || value < 0.0 || value > 100.0) {
        throw InvalidScoreException(studentNo, value);
    }
}

}  // namespace

Score::Score(std::string studentNo, std::string courseId, double value)
    : m_studentNo(std::move(studentNo)), m_courseId(std::move(courseId))
{
    validate(value, m_studentNo);
    m_value = value;
}

void Score::setValue(double value)
{
    validate(value, m_studentNo);
    m_value = value;
}

bool Score::operator==(const Score& other) const
{
    return m_studentNo == other.m_studentNo && m_courseId == other.m_courseId;
}
