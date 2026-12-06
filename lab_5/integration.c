#include <stdio.h>
#include <math.h>
#include <gsl/gsl_integration.h>
#include <gsl/gsl_errno.h>

typedef double (*integral_function)(double, void *);

typedef struct
{
  const char *name;
  integral_function function;
  double lower;
  double upper;
  double exact;
} test_function;

static double
polynomial (double x, void *params)
{
  (void) params;
  return x * x + x + 1.0;
}

static double
semicircle (double x, void *params)
{
  (void) params;
  return sqrt (1.0 - x * x);
}

static double
inverse_sqrt (double x, void *params)
{
  (void) params;
  return 1.0 / sqrt (x);
}

static double
sin_x (double x, void *params)
{
  (void) params;
  return sin (x);
}

static double
tan_x (double x, void *params)
{
  (void) params;
  return tan (x);
}

static double
log_x_plus_x2 (double x, void *params)
{
  (void) params;
  return log (x + x * x);
}

static double
midpoint_rectangle_fn (integral_function function, float a, float b, int n)
{
  if (n <= 0 || b <= a)
    return NAN;

  const double lower = (double) a;
  const double upper = (double) b;
  const double width = (upper - lower) / (double) n;
  double sum = 0.0;

  for (int i = 0; i < n; ++i)
    {
      const double x = lower + (i + 0.5) * width;
      sum += function (x, NULL);
    }

  return width * sum;
}

static void
print_rectangle_study (const test_function *item)
{
  const double epsilons[] = { 1e-3, 1e-4, 1e-5, 1e-6 };
  const int limit = 100000000;
  int thresholds[4] = { 0, 0, 0, 0 };

  printf ("\n%s, przedzial [%.12g, %.12g]\n",
          item->name, item->lower, item->upper);

  for (int n = 1; n <= limit;)
    {
      const double result = midpoint_rectangle_fn (
        item->function, (float) item->lower, (float) item->upper, n);
      const double error = fabs (result - item->exact);

      for (size_t e = 0; e < 4; ++e)
        if (thresholds[e] == 0 && error < epsilons[e])
          thresholds[e] = n;

      if (n == limit)
        break;
      n = (n < limit / 2) ? n * 2 : limit;
    }

  for (size_t e = 0; e < 4; ++e)
    {
      if (thresholds[e] != 0)
        {
          const double result = midpoint_rectangle_fn (
            item->function, (float) item->lower, (float) item->upper,
            thresholds[e]);
          printf ("  blad < %.0e: n = %d, wynik = %.15f, blad = %.3e\n",
                  epsilons[e], thresholds[e], result,
                  fabs (result - item->exact));
        }
      else
        printf ("  blad < %.0e: nie osiagnieto dla n <= %d\n",
                epsilons[e], limit);
    }
}

static int
gsl_qags_one (const test_function *item, double eps,
              double *result, double *abserr, size_t *intervals)
{
  gsl_function function;
  *intervals = 0;
  gsl_integration_workspace *workspace =
    gsl_integration_workspace_alloc (1000);
  if (workspace == NULL)
    return GSL_ENOMEM;

  function.function = item->function;
  function.params = NULL;

  gsl_set_error_handler_off ();
  const int status = gsl_integration_qags (
    &function, item->lower, item->upper, eps, eps, 1000,
    workspace, result, abserr);

  *intervals = workspace->size;
  gsl_integration_workspace_free (workspace);
  return status;
}

static void
print_gsl_study (const test_function *item)
{
  const double epsilons[] = { 1e-3, 1e-4, 1e-5, 1e-6 };

  printf ("\nGSL qags - %s\n", item->name);
  for (size_t e = 0; e < 4; ++e)
    {
      double result;
      double abserr;
      size_t intervals;
      const int status = gsl_qags_one (
        item, epsilons[e], &result, &abserr, &intervals);

      printf ("  eps = %.0e: wynik = %.15f, oszacowany blad = %.3e",
              epsilons[e], result, abserr);
      if (item->exact > 0.0)
        printf (", bled bezwzgledny = %.3e", fabs (result - item->exact));
      printf (", przedzialy = %zu, status = %d",
              intervals, status);
      if (status != GSL_SUCCESS)
        printf (" (%s)", gsl_strerror (status));
      putchar ('\n');
    }
}

int
main (void)
{
  const test_function first[] = {
    { "x^2 + x + 1", polynomial, 0.0, 1.0, 11.0 / 6.0 },
    { "sqrt(1 - x^2)", semicircle, 0.0, 1.0, M_PI / 4.0 },
    { "1/sqrt(x)", inverse_sqrt, 0.0, 1.0, 2.0 }
  };
  const test_function second[] = {
    { "sin(x)", sin_x, 0.0, M_PI, 2.0 },
    { "tan(x)", tan_x, 0.0, M_PI / 2.0, NAN },
    { "log(x + x^2)", log_x_plus_x2, 1.0, 4.0,
      6.0 * log (2.0) + 5.0 * log (5.0) - 6.0 }
  };

  printf ("Czesc I - metoda punktu srodkowego\n");
  for (size_t i = 0; i < sizeof (first) / sizeof (first[0]); ++i)
    print_rectangle_study (&first[i]);

  printf ("\nCzesc II - GSL_INTEG_GAUSS15 przez gsl_integration_qags\n");
  for (size_t i = 0; i < sizeof (first) / sizeof (first[0]); ++i)
    print_gsl_study (&first[i]);

  for (size_t i = 0; i < sizeof (second) / sizeof (second[0]); ++i)
    print_gsl_study (&second[i]);

  return 0;
}
