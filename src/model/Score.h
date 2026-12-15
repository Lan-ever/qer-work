#pragma once

#include <string>

// 一条成绩记录：构造时校验 0 至 100，保证进入系统后一定合法。
class Score
{
public:
    Score(std::string studentNo, std::string courseId, double value);

    const std::string& studentNo() const { return m_studentNo; }
    const std::string& courseId() const { return m_courseId; }
    double value() const { return m_value; }

    void setValue(double value);

    bool operator<(const Score& other) const { return m_value < other.m_value; }
    bool operator==(const Score& other) const;

private:
    std::string m_studentNo;
    std::string m_courseId;
    double m_value;
};
