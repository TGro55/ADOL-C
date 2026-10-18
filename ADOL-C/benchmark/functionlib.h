/* Function library for benchmarking */

/* #include <adolc/adolc.h> */
#include <cassert>
#include <complex>
#include <iostream>
#include <math.h>
#include <vector>

namespace benchmarkFunctions {

/****************************Helping Functions*******************************/

int factorial(int j) {
  if (j == 0) {
    return 1;
  }
  int result{1};
  for (size_t i = 1; i <= j; i++) {
    result *= i;
  }
  return result;
}

long long stirlingSecondKind(int n, int k) {
  // Base corner cases
  if (k < 0 || k > n)
    return 0;

  if (n == 0 && k == 0)
    return 1;

  if (k == 0)
    return 0;

  if (k == n)
    return 1;

  // dp[j] will store the value of S(i, j) for the current row i
  std::vector<long long> dp(k + 1, 0);
  dp[0] = 0; // S(i, 0) = 0 for i > 0

  // Iterate through all row levels up to n
  for (int i = 1; i <= n; ++i) {
    // Evaluate column limits for current row level
    int max_j = std::min(i, k);

    // Traverse backwards to update elements in place without overwriting needed
    // data
    for (int j = max_j; j >= 1; --j) {
      if (j == 1 || j == i) {
        dp[j] = 1; // S(i, 1) = 1 and S(i, i) = 1
      } else {
        dp[j] = dp[j - 1] + j * dp[j];
      }
    }
  }

  return dp[k];
}

/*******************************Test Functions*******************************/

template <typename T> std::vector<T> rastrigin(const std::vector<T> &indep) {
  T result = 10.0 * static_cast<T>(indep.size());
  for (std::size_t i = 0; i < indep.size(); ++i) {
    result += indep[i] * indep[i] - 10.0 * cos(2.0 * M_PI * indep[i]);
  }
  return {result};
}

template <typename T> std::vector<T> rosenbrock(const std::vector<T> &indep) {
  T result{};
  for (std::size_t i = 0; i < indep.size() - 1; ++i) {
    T term1 = 10.0 * (indep[i + 1] - indep[i] * indep[i]);
    T term2 = 1.0 - indep[i];
    result += term1 * term1 + term2 * term2;
  }
  return {result};
}

std::vector<double> rosenbrockDeriv(const std::vector<double> &indep,
                                    std::size_t order, std::size_t dir,
                                    std::size_t comp = 0) {
  const std::size_t n = indep.size();

  if (order < 1)
    throw std::invalid_argument("order must be >= 1");

  if (dir >= n)
    throw std::invalid_argument("dir must be between 0 and indep.size() - 1");

  std::vector<double> result(n, 0.0);

  // Ordinary gradient
  if (order == 1) {
    for (std::size_t i = 0; i + 1 < n; ++i) {
      const double x = indep[i];
      const double y = indep[i + 1];

      result[i] += 400.0 * x * x * x - 400.0 * x * y + 2.0 * x - 2.0;

      result[i + 1] += 200.0 * (y - x * x);
    }

    return result;
  }

  // From here on, we differentiate repeatedly in x_d.
  if (order >= 5)
    return result;

  for (std::size_t i = 0; i + 1 < n; ++i) {
    const double x = indep[i];
    const double y = indep[i + 1];

    if (dir == i) {
      // D_x^k f_i, followed by the gradient.

      switch (order) {
      case 2:
        result[i] += 1200.0 * x * x - 400.0 * y + 2.0;

        result[i + 1] += -400.0 * x;
        break;

      case 3:
        result[i] += 2400.0 * x;
        result[i + 1] += -400.0;
        break;

      case 4:
        result[i] += 2400.0;
        break;
      }
    } else if (dir == i + 1) {
      // Differentiating with respect to y.

      switch (order) {
      case 2:
        result[i] += -400.0 * x;
        result[i + 1] += 200.0;
        break;

      // D_y^2 f_i = 200, whose gradient is zero.
      case 3:
      case 4:
        break;
      }
    }
  }

  return result;
}

template <typename T> std::vector<T> expsinlog(const std::vector<T> &indep) {
  T result = sin(exp(indep[0])) + log(indep[0] * indep[0] + 1.0);
  return {result};
}

std::vector<double> expsinlogDeriv(const std::vector<double> &indep,
                                   std::size_t n, std::size_t dir = 0,
                                   std::size_t comp = 0) {
  int order = n;

  // First Term
  std::complex<double> sinexpTerm{0, 0};
  for (int k = 0; k <= order; k++) {
    sinexpTerm += std::complex<double>(stirlingSecondKind(order, k)) *
                  std::pow(std::complex<double>(0, std::exp(indep[0])), k);
  }
  sinexpTerm *= std::exp(std::complex<double>(0, std::exp(indep[0])));
  double term1 = sinexpTerm.imag();

  // Second Term
  double logTerm;
  if (order > 0) {
    auto mainDeriv = std::pow(std::complex<double>(indep[0], 1), -order);
    logTerm =
        2 * std::pow(-1, order - 1) * factorial(order - 1) * mainDeriv.real();
  } else {
    logTerm = std::log(indep[0] * indep[0] + 1);
  }

  return {term1 + logTerm};
}

template <typename T> std::vector<T> Cosines(const std::vector<T> &indep) {
  std::vector<T> result(indep.size());
  for (size_t i = 0; i < indep.size(); i++) {
    T sum{0};
    for (size_t j = 0; j <= i; j++) {
      sum += indep[j];
    }
    result[i] = cos(sum) * indep[i];
  }
  return result;
}

// Derivative of the k-th component of Cosines() order - 1 times wrt one
// direction and once wrt to all directions
std::vector<double> CosinesDeriv(const std::vector<double> &indep,
                                 std::size_t order, std::size_t dir,
                                 std::size_t comp) {
  assert(order >= 1 && dir < indep.size() && comp < indep.size());

  // Set up solution
  std::vector<double> gradient(indep.size(), 0.0);
  if (dir > comp) {
    return gradient;
  }
  // Get sum of components
  double sum{0};
  for (size_t i = 0; i <= comp; i++) {
    sum += indep[i];
  }

  // Prepare Derivatives
  double leftVal;
  double rightVal;
  switch (order % 4) {
  case 0:
    leftVal = std::cos(sum) * indep[comp];
    rightVal = std::sin(sum);
    break;
  case 1:
    leftVal = -1 * std::sin(sum) * indep[comp];
    rightVal = std::cos(sum);
    break;
  case 2:
    leftVal = -1 * std::cos(sum) * indep[comp];
    rightVal = -1 * std::sin(sum);
    break;
  case 3:
    leftVal = std::sin(sum) * indep[comp];
    rightVal = -1 * std::cos(sum);
    break;
  default:
    break;
  }

  // Calculate Derivatives by cases
  for (size_t i = 0; i < comp; i++) {
    if (dir < comp) {
      gradient[i] = leftVal;
    } else {
      gradient[i] = leftVal + (order - 1) * rightVal;
    }
  }
  if (dir < comp) {
    gradient[comp] = leftVal + rightVal;
  } else {
    gradient[comp] = leftVal + order * rightVal;
  }

  return gradient;
}

template <typename T>
std::vector<T> activeCubicLighthouse1(const std::vector<T> &indeps) {
  T p, q, d, r, u, u1, u2, v;
  std::vector<T> result(indeps.size());
  /*---------------------*/
  for (size_t i = 0; i < indeps.size(); i++) {
    p = tan(indeps[i]);
    q = p - 0.2;
    p /= 3.0;
    d = q * q;
    d -= p * p * p;
    /* 1. branch ----------*/
    r = sqrt(d);
    u = q + r;
    u1 = pow(fabs(u), 1.0 / 3.0);
    u2 = -u1;
    condassign(u, u, u1, u2);
    v = q - r;
    u1 = pow(fabs(v), 1.0 / 3.0);
    u2 = -u1;
    condassign(v, v, u1, u2);
    result[i] = u + v;
    /*---------------------*/
    result[i] += 2.0;
  }
  return result;
}

template <typename T>
std::vector<T> activeCubicLighthouse2(const std::vector<T> &indeps) {
  T p, q, d, r, u, v, c, a, b;
  T PI = 3.1415926536;
  std::vector<T> result(indeps.size());
  /*---------------------*/
  for (size_t i = 0; i < indeps.size(); i++) {
    p = tan(indeps[i]);
    q = p - 0.2;
    p /= 3.0;
    d = q * q;
    d -= p * p * p;
    /* 2. branch ----------*/
    p = fabs(p);
    p = sqrt(p);
    q /= p * p * p;
    a = acos(q);
    a /= 3.0;
    result[i] = cos(a);
    b = a + PI / 3.0;
    b = -cos(b);
    result[i] = fmin(result[i], b);
    b = a - PI / 3.0;
    b = -cos(b);
    result[i] = fmin(result[i], b);
    result[i] = 2.0 * result[i] * p;
    /*---------------------*/
    result[i] += 2.0;
  }
  return result;
}

template <typename T> std::vector<T> trigger(const std::vector<T> &indeps) {
  std::vector<T> result(7);
  result[0] = indeps[0] / 20 -
              1e-9 * (exp(30 * (indeps[4] - indeps[0])) +
                      exp(30 * (indeps[2] - indeps[0]))) -
              1.88e-7;
  result[0] += +.95e-7 * (exp(30 * (indeps[4] - indeps[1])) +
                          exp(30 * (indeps[2] - indeps[3])));
  result[1] = .99e-9 * exp(30 * (indeps[4] - indeps[0])) -
              1e-7 * exp(30 * (indeps[4] - indeps[1])) + .9901e-7;
  result[1] +=
      +(indeps[1] - indeps[2]) / 50 - (6 - indeps[1]) / indeps[5] - indeps[6];
  result[2] = 1e-11 * exp(30 * (indeps[2] - indeps[0])) +
              5e-9 * exp(30 * (indeps[2] - indeps[3])) - 5.01e-9;
  result[2] += -(indeps[1] - indeps[2]) / 50;
  result[3] = .99e-9 * exp(30 * (indeps[2] - indeps[0])) -
              1e-7 * exp(30 * (indeps[2] - indeps[3])) + .9901e-7;
  result[3] += -(6 - indeps[3]) / 5;
  result[4] = indeps[0] - 5.155103392445;
  result[5] = indeps[4] - 5.786953999546;
  result[6] = indeps[5] - 1.1294023667;
  return result;
}

template <typename T> std::vector<T> Sines(const std::vector<T> &indep) {
  std::vector<T> result;
  for (size_t i = 0; i < indep.size(); i++) {
    result.push_back(sin(indep[i]));
  }
  return result;
}

std::vector<double> SinesDeriv(const std::vector<double> &indep,
                               std::size_t order1, std::size_t dir1,
                               std::size_t comp1) {
  assert(order1 >= 1 && dir1 < indep.size() && comp1 < indep.size());
  int order = static_cast<int>(order1);
  int dir = static_cast<int>(dir1);
  int comp = static_cast<int>(comp1);

  std::vector<double> result(indep.size(), 0.0);
  if (dir == comp) {
    switch (order % 4) {
    case 0:
      result[dir] = std::sin(indep[dir]);
      break;
    case 1:
      result[dir] = std::cos(indep[dir]);
      break;
    case 2:
      result[dir] = -1 * std::sin(indep[dir]);
      break;
    case 3:
      result[dir] = -1 * std::cos(indep[dir]);
      break;
    }
  }
  return result;
}
} // namespace benchmarkFunctions