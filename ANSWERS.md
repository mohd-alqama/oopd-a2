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

## Q5 — Bulk Discounts

**Status:** Completed.

### Design Decisions

- Applied a 10% bulk discount to print items when 10 or more copies are purchased.
- Implemented the print discount in `Book::costFor()` and `Journal::costFor()`.
- Preserved the Q4 hardcover surcharge and combined it with the bulk discount for hardcover books.
- Updated `ElectronicResource::costFor()` so the first 50 seats are charged at the listed unit price and each additional seat costs half the listed unit price.
- Kept the electronic resource platform fee unchanged when applying the seat discount.
- Preserved positive-quantity validation and used integer minor currency units for percentage calculations.
- Added tests for quantities below and at the 10-copy threshold, hardcover bulk pricing, electronic pricing at 50 and 51 seats, larger seat quantities, and invalid quantities.
- Extended the demo with examples of the print bulk discount and electronic seat pricing.

### Written Answer — Bulk Discounts

Print items receive a 10% discount when 10 or more copies are purchased. For example, 10 paperback copies priced at 450.00 each cost 4,050.00 after the discount. Hardcover pricing retains the 20% surcharge from Q4, with the bulk discount also applied when the quantity reaches 10 copies.

For electronic resources, the first 50 seats are charged at the listed unit price, and each seat beyond the 50th costs half the listed unit price. The platform fee remains unchanged. For example, an electronic resource priced at 150.00 per seat with a 2,000.00 platform fee costs 9,575.00 for 51 seats.


## Q6 — Taxes

**Status:** Completed.

### Design Decisions

- Added configurable tax rates for print and electronic resources using `TaxRates`.
- Expressed tax rates as whole percentages, with defaults of 0% to preserve existing behavior unless rates are configured.
- Retained `quote()` for pre-tax prices and added `quotePostTax()` for tax-inclusive prices.
- Updated purchase records to store both pre-tax and post-tax costs.
- Rounded tax to the nearest minor currency unit using integer arithmetic.
- Used post-tax costs for overall budget and category quota checks.
- Updated acquisition reports to display pre-tax and post-tax costs for each order and totals. `totalSpent()` reports approved post-tax spending.
- Added tests for separate tax rates, tax-inclusive quotes, budget rejection caused by tax, report totals, and invalid tax rates.
- Extended the demo to show configurable taxes, using 10% for print items and 5% for electronic items.

### Written Answer — Taxes

Print and electronic items use separate configurable tax rates. The pre-tax quote remains available through `quote()`, while `quotePostTax()` returns the cost including tax. Tax is rounded to the nearest minor currency unit.

Purchase records and reports show both pre-tax and post-tax costs and totals. Budget and category quotas are checked against the post-tax cost, so a purchase can be rejected when its tax-inclusive cost exceeds the remaining allowance. The default tax rates are 0% to preserve existing behavior until rates are configured. The demo illustrates the feature with a 10% print tax rate and a 5% electronic tax rate.

## Q7 — Category Title Limits

**Status:** Completed.

### Design Decisions

- Added configurable title limits per resource category in `AcquisitionManager`.
- Counted distinct catalogue resource IDs, so purchasing additional copies or seats of an already-purchased resource does not consume another title slot.
- Kept title limits independent between categories, including separate limits for e-books and other electronic resources.
- Left categories unlimited when no title limit is configured; added methods to set, query, and remove limits.
- Checked the title limit during purchase validation, direct purchases, and batch processing.
- Updated the count only after a purchase is approved, so rejected purchases do not consume title slots.
- Added tests for title-limit enforcement, repeat purchases, independent category limits, unchanged holdings and budget after rejection, and batch processing.
- Extended the demo with an example showing that a new title is rejected after the category limit is reached.

### Written Answer — Category Title Limits

A category can be configured with a maximum number of distinct titles that may be purchased. The acquisition manager tracks purchased resource IDs separately for each category. Buying more copies or seats of an existing resource does not increase the distinct-title count, while purchasing a new resource ID consumes another title slot. If the limit has been reached, a new title is rejected without changing budget usage or catalogue holdings. Categories without a configured title limit remain unlimited.

## Q8 — Order Cancellation

**Status:** Completed.

### Design Decisions

- Added `Budget::refund()` to reverse previously committed unit and spending usage, restoring overall budget and category quota allowances.
- Added `AcquisitionManager::cancel(orderNo)` to cancel an approved purchase by its order number.
- Validated that the order exists, is approved, has not already been cancelled, and has sufficient catalogue holdings before applying the cancellation.
- Reduced catalogue holdings by the cancelled quantity and refunded the original post-tax cost.
- Preserved the original purchase record and appended a separate cancellation record with its own order number and a reference to the original order.
- Updated reports to mark cancelled purchases and cancellation records as `CANCELLED`, while excluding cancelled purchases from active spending totals.
- Updated distinct-title tracking so a title slot is released only after all approved purchases of that resource have been cancelled.
- Added tests for budget and quota refunds, holdings reduction, tax-inclusive refunds, history preservation, invalid and duplicate cancellations, report totals, and title-limit restoration.

### Written Answer — Order Cancellation

An approved purchase can be cancelled using its order number. Cancellation refunds the original post-tax cost to the overall budget and category spending allowance, restores the purchased unit quota, and reduces catalogue holdings by the cancelled quantity. The original purchase remains in the order history, and a separate cancellation record is added with a reference to the original order. Unknown, rejected, and already-cancelled orders are rejected. Cancelled purchases are excluded from active spending totals, and a distinct-title slot is released only when no active purchase of that title remains.

## Q9 — Department Budgets

**Status:** Completed.

### Design Decisions

- Registered named departments with independent `Budget` objects using `AcquisitionManager::addDepartment()`.
- Retained the original constructor and purchase methods; requests without a department continue to use the `General` budget.
- Added department-aware purchase validation and purchase overloads.
- Added a department field to purchase requests and order records, including rejected requests and cancellation records.
- Routed batch requests to the budget belonging to the department named in each request.
- Refunded cancellations to the same department budget that funded the original purchase.
- Included department names in the acquisition report.
- Rejected empty or duplicate department registrations and unknown department names.
- Added tests for independent budget usage, category quotas, batch routing, unknown departments, cancellation refunds, and report labels.

### Written Answer — Department Budgets

Each department is registered with its own `Budget` object, which maintains its own overall spending allowance and category quotas. A purchase request identifies the department to charge, and the acquisition manager checks and updates that department's budget. Batch requests are routed individually according to their department names. If an approved order is cancelled, its post-tax cost and unit quota are refunded to the original department, and the catalogue holdings are reduced accordingly. The order history and report retain the department name for purchases, rejected requests, and cancellation records. Requests using the legacy API are charged to the default `General` department.

Department budget objects are supplied by the caller and must remain alive while the acquisition manager uses them.

## Q10 — Year-end Rollover

**Status:** Completed.

### Design Decisions

- Added `Budget::rollover(int carryForwardPercent)` to create a new year's budget from the current year's unspent amount.
- Validated the carry-forward percentage as an inclusive range from 0 to 100.
- Used integer minor-unit arithmetic and rounded down to the nearest minor unit.
- Copied category quota limits into the new budget while resetting spending and category usage to zero.
- Left the current year's budget unchanged.
- Added tests for partial, zero-percent, and full carry-forward; rounding; quota preservation; fresh usage; unchanged source state; and invalid percentages.
- Extended the demo to show a 60% year-end rollover.

### Written Answer — Year-end Rollover

The new budget is calculated by multiplying the current budget's unspent amount by the configured carry-forward percentage. The percentage must be between 0 and 100 inclusive. Calculations use integer minor currency units, with fractional minor units rounded down. The resulting amount becomes the next year's total budget. Category quota limits are retained, while spending and quota usage start at zero for the new year. The original budget is not modified.

## Q11 — All-or-Nothing Batch

**Status:** Completed.

### Design Decisions

The existing one-argument `processBatch(reqs)` retains its sequential, best-effort behavior. A new overload, `processBatch(reqs, allOrNothing)`, enables all-or-nothing processing when the flag is `true`.

In all-or-nothing mode, the service simulates requests against copies of the registered budgets and title-limit state. If any request fails validation, the batch is rejected without applying purchases to the real budgets or holdings. The returned records explain the failure and indicate that the other requests were aborted. If every request passes, the service applies the purchases in order.

### Written Answer — All-or-Nothing Processing

All-or-nothing batch processing ensures that a batch does not partially succeed because of a rejected request. The service first checks the requests against simulated budget and title-limit state. If any request cannot be approved, no purchase from the batch is applied. If every request is valid, all purchases are processed in order. The original `processBatch(reqs)` interface continues to use best-effort processing for compatibility.


## Q12 — Vendors

**Status:** Completed.

### Design Decisions

- Added vendor offers per resource, with a vendor name and unit price.
- Registering the same vendor again updates that vendor's offer for the resource.
- Selects the offer with the lowest calculated total for the requested quantity; ties retain the first registered offer.
- Preserves resource-specific pricing rules, including hardcover premiums, bulk discounts, journal subscription years, electronic platform fees, and tiered seat prices.
- Uses the selected offer for quotes, tax-inclusive quotes, budget validation, direct purchases, and batch simulation.
- Records the selected vendor in purchase and cancellation records and includes it in acquisition reports.
- Rejects unknown resource IDs, empty vendor names, and negative vendor prices.
- Added regression tests and a demo for vendor selection and compatibility with existing pricing and purchasing behavior.

### Written Answer — Vendor Selection

A resource can have offers from multiple vendors, each with its own unit price. For each requested quantity, the acquisition manager calculates the total cost under each offer using the resource's pricing rules and selects the lowest-cost vendor. The selected cost is used for tax calculations, budget and quota checks, and purchasing. The order history identifies the vendor used, including on cancellation records. If no vendor offers are registered for a resource, its existing resource price is used.


## Q13 — Catalogue Searches

**Status:** Completed and verified.

### Design Decisions

- Added `Catalog::searchAuthor()` for case-insensitive partial matches against book and e-book author names.
- Added `Catalog::searchIdentifier()` for exact ISBN matches on books/e-books and exact ISSN matches on journals.
- Added `Catalog::searchYearRange()` for inclusive publication-year ranges across all resource types.
- Kept the existing query return type and ID-sorted result order.
- Empty author/identifier searches return no results; reversed year ranges throw `std::invalid_argument`.
- Added tests for matching, non-matching, case-insensitive author queries, identifier types, inclusive year boundaries, and invalid ranges, plus a Q13 demo.


## Q14 — Lending

**Status:** Completed and verified.

### Design Decisions

- Added patron-aware borrowing and return operations for print resources.
- Added patron-aware open/close session operations for electronic resources.
- Enforced print-copy limits using catalogue holdings and current borrowing records.
- Enforced electronic concurrency limits using licensed-seat holdings and active sessions.
- Prevented duplicate borrowing/session entries for the same patron and resource.
- Rejected empty patron IDs, unknown resources, wrong resource types, unavailable copies/seats, and unmatched returns/session closures.
- Added tests and a demo for borrowing, returning, opening sessions, closing sessions, and limit enforcement.

### Written Answer — Lending

Print resources can be borrowed while copies are available. The catalogue tracks the patron holding each borrowed copy, and a return is accepted only when that patron has borrowed the resource. Electronic resources use sessions instead of physical borrowing. The number of concurrent sessions cannot exceed the number of licensed seats held by the library. Closing a session releases its seat. Operations on unknown resources, invalid patron IDs, incorrect resource types, or unavailable copies/seats are rejected.


## Q15 — Currency-aware Money

**Status:** Completed and verified.

### Design Decisions

- Added a currency code to `Money`, defaulting to `INR` for compatibility with existing calls.
- Added currency-aware constructors through `Money::of()` and `Money::fromMinor()`, plus a `currencyCode()` accessor.
- Addition, subtraction, and all six comparison operators reject mismatched currency codes with `std::invalid_argument`.
- Multiplication preserves the amount's currency.
- Preserved the existing numeric `toString()` representation.
- Updated pricing, tax, and rollover calculations to preserve currency codes.
- Added regression tests and a demo for same-currency and mixed-currency operations.

### Written Answer — Currency-aware Money

Each `Money` amount carries a currency code. Addition, subtraction, and comparisons are permitted only when both amounts use the same currency; otherwise, the operation throws `std::invalid_argument`. Multiplication preserves the original currency. The default currency is `INR` to maintain compatibility with existing calls, and currency codes are preserved throughout pricing, tax, and budget rollover calculations.

## Q16 — Standard Assertions

**Status:** Completed and verified.

### Design Decisions

- Replaced the custom `CHECK` macro with standard C++ `assert`.
- Replaced `CHECK_THROWS` with a typed `assertThrows` helper that verifies the expected exception type.
- Removed the custom check counters and failure-summary logic.
- Updated the demo with a note documenting the use of standard assertions.
- Built the project and ran the test executable and CTest successfully.

### Written Answer — Standard Assertions

The custom test macros were replaced with the standard `assert` facility from `<cassert>`. Tests that expect exceptions use a helper that catches the specified exception type and asserts that it was thrown. This removes the custom assertion macros while retaining checks for expected results and exception behavior.
