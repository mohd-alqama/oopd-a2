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

## Q3 — AudioBook and Thesis

**Status:** Completed.

### Design Decisions

- Derived `AudioBook` from `ElectronicResource` because an audiobook uses digital access and seat-based licensing. This reuses the existing access URL, license model, platform fee, and pricing behavior.
- Added the narrator and duration in minutes to `AudioBook`.
- Reject audiobook durations less than or equal to zero with `std::invalid_argument`.
- Derived `Thesis` directly from `Resource` because a thesis is an academic work and does not inherently require digital access or electronic licensing.
- Added the university, degree, and supervisor fields to `Thesis`.
- Defaulted the thesis unit price to zero because theses are usually free of cost.
- Added `AudioBook` and `Thesis` to `ResourceCategory`, `categoryName()`, budget category reporting, the public umbrella header, and CMake source registration.
- Added tests for both classes, including their metadata, categories, pricing, output, and invalid audiobook duration. Added both resource types to the demo.

### Inheritance Justification

`AudioBook` inherits from `ElectronicResource` to reuse digital-access and licensing behavior rather than duplicating it. `Thesis` inherits directly from `Resource` because its academic metadata and usual zero cost do not require electronic-resource behavior.

## Q4 — Hardcover Pricing

**Status:** Completed.

### Design Decisions

- Overrode `Book::costFor(int quantity)` to apply the hardcover price increase.
- Hardcover books cost 20% more than the listed price; paperback books retain the original pricing.
- Reused `Resource::costFor()` to preserve the existing positive-quantity validation and base calculation.
- Used integer minor currency units for the percentage calculation to avoid floating-point arithmetic.
- Added tests for hardcover pricing with one and multiple copies, unchanged listed unit price, invalid quantities, and polymorphic pricing through a `Resource` reference.
- Updated the demo budget and purchase comments to reflect the new hardcover costs.

### Written Answer — Hardcover Pricing

Hardcover books cost 120% of their listed price. For a listed unit price of 100.00, the cost of one hardcover copy is 120.00, and three copies cost 360.00. Paperback books continue to use their listed unit price without the surcharge.
