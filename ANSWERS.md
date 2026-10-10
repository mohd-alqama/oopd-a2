# OOPD Assignment 2 — Answers

## Questions Attempted

- Q1 — Journal: Completed.

## Q1 — Design Decisions

- Added `Journal` as a subclass of `Resource`.
- Stored the ISSN, number of issues per year, and subscription length in years.
- Made the subscription length default to one year.
- Throws `std::invalid_argument` when the subscription length is less than one.
- Used the annual subscription price as `unitPrice`.
- Calculated the total cost as `unitPrice × copies × subscriptionYears`.
- Added `Journal` to `ResourceCategory`, `categoryName()`, and `kAllCategories` so journal quotas and budget reports are supported.
- Overrode `printDetails()` to display the ISSN, issues per year, and subscription length.

## Written Answers

### Q1 — Journal Pricing

The total subscription cost is the annual subscription price per copy multiplied by the number of copies and the subscription length in years.

## Q2 — EBook

**Status:** Completed.

### Design Decisions

- Derived `EBook` from `ElectronicResource`.
- Added authors, ISBN, file format, and DRM-protection status.
- Reused `joinAuthors()` for consistent author formatting.
- Inherited pricing unchanged from `ElectronicResource`.
- Added a distinct `EBook` category and registered it in budget reporting.

### Written Answer — Code Duplication

`Book` and `EBook` duplicate the authors and ISBN fields, their accessors, and the code that prints those fields. A shared metadata base class or reusable metadata component could centralize this common functionality and reduce duplication.
