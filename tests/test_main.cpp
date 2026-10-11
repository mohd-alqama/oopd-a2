// Minimal self-contained test runner (no external framework needed).

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "bookmgmt/bookmgmt.h"

using namespace bookmgmt;

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) {                                                           \
            ++g_failures;                                                        \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #cond \
                      << "\n";                                                   \
        }                                                                        \
    } while (0)

#define CHECK_THROWS(expr, ExType)            \
    do {                                      \
        bool thrown_ = false;                 \
        try {                                 \
            (void)(expr);                     \
        } catch (const ExType&) {             \
            thrown_ = true;                   \
        } catch (...) {                       \
        }                                     \
        CHECK(thrown_ && "expected " #ExType); \
    } while (0)

static void testMoney() {
    CHECK(Money::of(12, 5).toString() == "12.05");
    CHECK(Money::of(-3, 50).toString() == "-3.50");
    CHECK(Money::fromMinor(7).toString() == "0.07");
    CHECK(Money::of(10) + Money::of(0, 50) == Money::fromMinor(1050));
    CHECK(Money::of(3) * 4 == Money::of(12));
    CHECK(Money::of(1) < Money::of(2));
    CHECK_THROWS(Money::of(1, 100), std::invalid_argument);

    // Q15: currency-aware money operations.
    const Money usd = Money::of(10, 50, "USD");
    const Money usdOther = Money::of(2, 25, "USD");
    const Money eur = Money::of(10, 50, "EUR");
    CHECK(Money::of(1).currencyCode() == "INR");
    CHECK(usd.currencyCode() == "USD");
    CHECK(Money::fromMinor(1050, "USD").currencyCode() == "USD");
    CHECK((usd + usdOther) == Money::of(12, 75, "USD"));
    CHECK((usd - usdOther) == Money::of(8, 25, "USD"));
    CHECK((usd * 2).currencyCode() == "USD");
    CHECK_THROWS(usd + eur, std::invalid_argument);
    CHECK_THROWS(usd - eur, std::invalid_argument);
    CHECK_THROWS(usd == eur, std::invalid_argument);
    CHECK_THROWS(usd != eur, std::invalid_argument);
    CHECK_THROWS(usd < eur, std::invalid_argument);
    CHECK_THROWS(usd <= eur, std::invalid_argument);
    CHECK_THROWS(usd > eur, std::invalid_argument);
    CHECK_THROWS(usd >= eur, std::invalid_argument);
    CHECK_THROWS(Money::of(1, 0, ""), std::invalid_argument);
}

static void testResourcesAndCost() {
    Book b("B1", "T", {"A", "B", "C"}, "isbn", "P", 2020, Money::of(100));
    CHECK(b.category() == ResourceCategory::Book);
    CHECK(!b.isDigital());
    CHECK(b.costFor(3) == Money::of(300));
    CHECK_THROWS(b.costFor(0), std::invalid_argument);
    CHECK(joinAuthors(b.authors()) == "A, B and C");

    // Q4: Hardcover books cost 20% more than their listed unit price.
    Book hardcover("B-HC", "Hardcover Test", {"Author"}, "isbn-hc",
                   "Publisher", 2026, Money::of(100),
                   1, Binding::Hardcover);
    CHECK(hardcover.costFor(1) == Money::of(120));
    CHECK(hardcover.costFor(3) == Money::of(360));
    CHECK(hardcover.unitPrice() == Money::of(100));
    CHECK_THROWS(hardcover.costFor(0), std::invalid_argument);

    const Resource& hardcoverResource = hardcover;
    CHECK(hardcoverResource.costFor(2) == Money::of(240));

    // Q5: Bulk discounts for print items, preserving Q4 hardcover pricing.
    Book bulkPaperback("B-BULK", "Bulk Paperback", {"Author"}, "isbn-bulk",
                       "Publisher", 2026, Money::of(100));
    CHECK(bulkPaperback.costFor(9) == Money::of(900));
    CHECK(bulkPaperback.costFor(10) == Money::of(900));
    CHECK(hardcover.costFor(9) == Money::of(1080));
    CHECK(hardcover.costFor(10) == Money::of(1080));

    // Q1 and Q5: journal bulk discount applies to subscription total.
    Journal bulkJournal("J-BULK", "Bulk Journal", "2222-3333", 12,
                        "Publisher", 2026, Money::of(100), 2);
    CHECK(bulkJournal.costFor(9) == Money::of(1800));
    CHECK(bulkJournal.costFor(10) == Money::of(1800));

    // Q5: electronic seats after the 50th cost half price.
    ElectronicResource bulkElectronic(
        "R-BULK", "Bulk Electronic", "Publisher", 2026, Money::of(10),
        "url", LicenseModel::Perpetual, Money::of(100));
    CHECK(bulkElectronic.costFor(50) == Money::of(600));
    CHECK(bulkElectronic.costFor(51) == Money::of(605));
    CHECK(bulkElectronic.costFor(60) == Money::of(650));
    CHECK_THROWS(bulkElectronic.costFor(0), std::invalid_argument);

    // Q1: Journal subscription pricing and details.
    Journal j("J1", "Science Journal", "1234-5678", 12, "Science Press",
              2025, Money::of(500));

    CHECK(j.category() == ResourceCategory::Journal);
    CHECK(j.subscriptionYears() == 1);
    CHECK(j.issuesPerYear() == 12);
    CHECK(j.issn() == "1234-5678");
    CHECK(j.costFor(2) == Money::of(1000));

    Journal multiYear("J2", "Research Journal", "8765-4321", 6,
                      "Research Press", 2024, Money::of(200), 3);
    CHECK(multiYear.costFor(2) == Money::of(1200));

    CHECK_THROWS(
        Journal("J3", "Invalid Journal", "1111-2222", 12, "Press",
                2025, Money::of(100), 0),
        std::invalid_argument);

    CHECK_THROWS(j.costFor(0), std::invalid_argument);

    std::ostringstream journalOutput;
    journalOutput << j;
    CHECK(journalOutput.str().find("ISSN: 1234-5678") != std::string::npos);
    CHECK(journalOutput.str().find("issues per year: 12") != std::string::npos);
    CHECK(journalOutput.str().find("subscription years: 1") != std::string::npos);


    ElectronicResource e("R1", "DB", "P", 2026, Money::of(10), "url",
                         LicenseModel::AnnualSubscription, Money::of(100));
    CHECK(e.isDigital());
    CHECK(e.costFor(5) == Money::of(150));

    CHECK(e.category() == ResourceCategory::ElectronicResource);

    // Polymorphism through a base-class reference
    const Resource& r = e;
    CHECK(r.costFor(1) == Money::of(110));
    std::ostringstream os;
    os << r;
    CHECK(os.str().find("platform fee: 100.00") != std::string::npos);

    // Q2: EBook metadata, category, inherited pricing and details.
    EBook ebook("EB1", "C++ Fundamentals",
                {"Alice Author", "Bob Writer"},
                "978-1234567890", "Digital Press", 2026,
                Money::of(20), "https://example.com/ebook",
                EBookFormat::EPUB, true,
                LicenseModel::AnnualSubscription, Money::of(50));

    CHECK(ebook.category() == ResourceCategory::EBook);
    CHECK(ebook.isDigital());
    CHECK(ebook.authors().size() == 2);
    CHECK(ebook.isbn() == "978-1234567890");
    CHECK(ebook.format() == EBookFormat::EPUB);
    CHECK(ebook.drmProtected());

    CHECK_THROWS(
        EBook("EB-INVALID", "Invalid Format", {"Author"}, "ISBN",
              "Publisher", 2026, Money::of(10), "url",
              static_cast<EBookFormat>(999), false),
        std::invalid_argument);
    CHECK(ebook.costFor(5) == Money::of(150));

    std::ostringstream ebookOutput;
    ebookOutput << ebook;
    const std::string ebookText = ebookOutput.str();

    CHECK(ebookText.find("access url: https://example.com/ebook") !=
          std::string::npos);
    CHECK(ebookText.find("platform fee: 50.00") != std::string::npos);
    CHECK(ebookText.find("authors: Alice Author and Bob Writer") !=
          std::string::npos);
    CHECK(ebookText.find("isbn: 978-1234567890") != std::string::npos);
    CHECK(ebookText.find("file format: EPUB") != std::string::npos);
    CHECK(ebookText.find("DRM protected: yes") != std::string::npos);

    CHECK(ebookText.find("access url:") < ebookText.find("authors:"));

    CHECK_THROWS(Book("", "T", {}, "", "", 2000, Money::of(1)), std::invalid_argument);
    CHECK_THROWS(Book("B", "T", {}, "", "", 2000, Money::fromMinor(-1)),
                 std::invalid_argument);

    // Q3: AudioBook inherits digital access and seat-based licensing.
    AudioBook audio("AB1", "C++ Audio Guide", "Alex Narrator", 240,
                    "Digital Press", 2026, Money::of(20),
                    "https://example.com/audio",
                    LicenseModel::AnnualSubscription, Money::of(50));

    CHECK(audio.category() == ResourceCategory::AudioBook);
    CHECK(audio.isDigital());
    CHECK(audio.narrator() == "Alex Narrator");
    CHECK(audio.durationMinutes() == 240);
    CHECK(audio.costFor(3) == Money::of(110));

    std::ostringstream audioOutput;
    audioOutput << audio;
    const std::string audioText = audioOutput.str();
    CHECK(audioText.find("narrator: Alex Narrator") != std::string::npos);
    CHECK(audioText.find("duration (minutes): 240") != std::string::npos);
    CHECK(audioText.find("access url: https://example.com/audio") !=
          std::string::npos);

    CHECK_THROWS(
        AudioBook("AB2", "Invalid Audio", "Narrator", 0, "Press", 2026,
                  Money::of(20), "https://example.com/audio"),
        std::invalid_argument);

    // Q3: Thesis inherits directly from Resource and is free by default.
    Thesis thesis("T1", "Sample Thesis", "Example University", "M.Tech",
                  "Dr. Supervisor", "University Press", 2025);

    CHECK(thesis.category() == ResourceCategory::Thesis);
    CHECK(!thesis.isDigital());
    CHECK(thesis.university() == "Example University");
    CHECK(thesis.degree() == "M.Tech");
    CHECK(thesis.supervisor() == "Dr. Supervisor");
    CHECK(thesis.costFor(2) == Money::of(0));

    std::ostringstream thesisOutput;
    thesisOutput << thesis;
    const std::string thesisText = thesisOutput.str();
    CHECK(thesisText.find("university: Example University") != std::string::npos);
    CHECK(thesisText.find("degree: M.Tech") != std::string::npos);
    CHECK(thesisText.find("supervisor: Dr. Supervisor") != std::string::npos);
}

static void testCatalog() {
    Catalog c;
    c.emplace<Book>("B1", "Clean Code", std::vector<std::string>{"M"}, "i", "P", 2008,
                    Money::of(1));
    c.emplace<Book>("B2", "Clean Architecture", std::vector<std::string>{"M"}, "i", "P",
                    2017, Money::of(1));
    c.emplace<ElectronicResource>("R1", "ACM Digital Library", "ACM", 2026, Money::of(1),
                                  "url");
    c.emplace<EBook>("EB1", "Digital Book",
                     std::vector<std::string>{"Author"}, "ebook-isbn",
                     "Publisher", 2026, Money::of(10), "https://example.com",
                     EBookFormat::PDF, false);

    CHECK(c.size() == 4);
    CHECK(c.contains("B1"));
    CHECK(c.find("nope") == nullptr);
    CHECK_THROWS(c.get("nope"), NotFoundError);
    CHECK_THROWS(c.emplace<Book>("B1", "dup", std::vector<std::string>{}, "", "", 1,
                                 Money::of(1)),
                 DuplicateIdError);

    CHECK(c.searchTitle("clean").size() == 2);

    // Q13: author, ISBN/ISSN, and inclusive publication-year searches.
    Catalog searchCatalog;
    searchCatalog.emplace<Book>("B3", "Older Reference", std::vector<std::string>{"Jane Smith"},
                                "978-OLD", "Reference Press", 1999, Money::of(2));
    searchCatalog.emplace<Journal>("J13", "Science Review", "2049-3630", 4,
                                   "Science Press", 2010, Money::of(3));
    searchCatalog.emplace<EBook>("EB2", "Modern C++", std::vector<std::string>{"Jane Smith"},
                                "978-DIGITAL", "Digital Press", 2022, Money::of(4),
                                "https://example.com/modern", EBookFormat::EPUB, false);

    const auto authorResults = searchCatalog.searchAuthor("jAnE sMi");
    CHECK(authorResults.size() == 2);
    CHECK(authorResults[0]->id() == "B3");
    CHECK(authorResults[1]->id() == "EB2");
    CHECK(searchCatalog.searchAuthor("missing author").empty());
    CHECK(searchCatalog.searchAuthor("").empty());

    const auto isbnResults = searchCatalog.searchIdentifier("978-OLD");
    CHECK(isbnResults.size() == 1);
    CHECK(isbnResults[0]->id() == "B3");
    CHECK(searchCatalog.searchIdentifier("978-OLD").size() == 1);
    CHECK(searchCatalog.searchIdentifier("2049-3630").size() == 1);
    CHECK(searchCatalog.searchIdentifier("not-an-identifier").empty());
    CHECK(searchCatalog.searchIdentifier("").empty());

    const auto yearResults = searchCatalog.searchYearRange(2010, 2022);
    CHECK(yearResults.size() == 2);
    CHECK(yearResults[0]->id() == "EB2");
    CHECK(yearResults[1]->id() == "J13");
    CHECK(searchCatalog.searchYearRange(1999, 1999).size() == 1);
    CHECK(searchCatalog.searchYearRange(2030, 2040).empty());
    CHECK_THROWS(searchCatalog.searchYearRange(2022, 2010), std::invalid_argument);
    CHECK(c.byCategory(ResourceCategory::ElectronicResource).size() == 1);
    CHECK(c.byCategory(ResourceCategory::EBook).size() == 1);
    CHECK(c.where([](const Resource& r) { return r.isDigital(); }).size() == 2);

    CHECK(c.holdings("B1") == 0);
    c.addHoldings("B1", 3);
    CHECK(c.holdings("B1") == 3);
    CHECK_THROWS(c.addHoldings("B1", -5), std::invalid_argument);

    c.remove("R1");
    CHECK(c.size() == 3);
    CHECK_THROWS(c.remove("R1"), NotFoundError);
}


static void testLendingQ14() {
    Catalog catalog;
    catalog.emplace<Book>("L-B", "Print Book", std::vector<std::string>{"Author"},
                          "L-ISBN", "Press", 2024, Money::of(10));
    catalog.emplace<Journal>("L-J", "Print Journal", "1111-2222", 12,
                             "Press", 2024, Money::of(5));
    catalog.emplace<EBook>("L-EB", "Digital Book", std::vector<std::string>{"Author"},
                           "L-EISBN", "Digital Press", 2024, Money::of(2),
                           "https://example.com", EBookFormat::PDF, false);

    catalog.addHoldings("L-B", 2);
    catalog.addHoldings("L-J", 1);
    catalog.addHoldings("L-EB", 2);

    // Q14: lending and electronic sessions.
    CHECK(catalog.availableCopies("L-B") == 2);
    catalog.borrowCopy("L-B", "P1");
    catalog.borrowCopy("L-B", "P2");
    CHECK(catalog.borrowedCopies("L-B") == 2);
    CHECK(catalog.availableCopies("L-B") == 0);
    CHECK_THROWS(catalog.borrowCopy("L-B", "P3"), std::invalid_argument);
    CHECK_THROWS(catalog.borrowCopy("L-B", "P1"), std::invalid_argument);
    CHECK_THROWS(catalog.returnCopy("L-B", "P3"), std::invalid_argument);
    catalog.returnCopy("L-B", "P1");
    CHECK(catalog.availableCopies("L-B") == 1);
    CHECK(catalog.borrowedCopies("L-B") == 1);
    CHECK_THROWS(catalog.borrowCopy("L-B", ""), std::invalid_argument);
    CHECK_THROWS(catalog.borrowCopy("missing", "P1"), NotFoundError);
    CHECK_THROWS(catalog.borrowCopy("L-EB", "P1"), std::invalid_argument);
    CHECK_THROWS(catalog.openSession("L-B", "P1"), std::invalid_argument);

    catalog.borrowCopy("L-J", "P4");
    CHECK(catalog.availableCopies("L-J") == 0);
    catalog.returnCopy("L-J", "P4");

    CHECK(catalog.availableSeats("L-EB") == 2);
    catalog.openSession("L-EB", "P1");
    catalog.openSession("L-EB", "P2");
    CHECK(catalog.activeSessions("L-EB") == 2);
    CHECK(catalog.availableSeats("L-EB") == 0);
    CHECK_THROWS(catalog.openSession("L-EB", "P3"), std::invalid_argument);
    CHECK_THROWS(catalog.openSession("L-EB", "P1"), std::invalid_argument);
    CHECK_THROWS(catalog.closeSession("L-EB", "P3"), std::invalid_argument);
    catalog.closeSession("L-EB", "P1");
    CHECK(catalog.activeSessions("L-EB") == 1);
    CHECK(catalog.availableSeats("L-EB") == 1);
    CHECK_THROWS(catalog.openSession("L-EB", ""), std::invalid_argument);
    CHECK_THROWS(catalog.openSession("missing", "P1"), NotFoundError);
    CHECK_THROWS(catalog.closeSession("L-B", "P2"), std::invalid_argument);
    CHECK_THROWS(catalog.availableSeats("L-B"), std::invalid_argument);
    CHECK_THROWS(catalog.availableCopies("L-EB"), std::invalid_argument);
}

static void testBudget() {
    Budget b(Money::of(1000));

    b.setQuota(ResourceCategory::Book, {5, Money::of(400)});

    CHECK(b.check(ResourceCategory::Book, 2, Money::of(200)).empty());
    CHECK(!b.check(ResourceCategory::Book, 6, Money::of(10)).empty());   // units
    CHECK(!b.check(ResourceCategory::Book, 1, Money::of(401)).empty());  // spend
    CHECK(!b.check(ResourceCategory::ElectronicResource, 1, Money::of(1001)).empty());  // overall
    CHECK(b.check(ResourceCategory::ElectronicResource, 1, Money::of(900)).empty());    // no quota

    // Q2: EBook quota is independent of the electronic-resource quota.
    Budget ebookBudget(Money::of(1000));
    ebookBudget.setQuota(ResourceCategory::ElectronicResource, {5, Money::of(400)});
    ebookBudget.setQuota(ResourceCategory::EBook, {2, Money::of(100)});

    CHECK(ebookBudget.check(ResourceCategory::EBook, 1, Money::of(50)).empty());
    CHECK(!ebookBudget.check(ResourceCategory::EBook, 3, Money::of(10)).empty());

    ebookBudget.commit(ResourceCategory::EBook, 1, Money::of(50));
    CHECK(ebookBudget.usageFor(ResourceCategory::EBook).units == 1);
    CHECK(ebookBudget.usageFor(ResourceCategory::ElectronicResource).units == 0);

    b.commit(ResourceCategory::Book, 4, Money::of(300));
    CHECK(b.spent() == Money::of(300));
    CHECK(*b.unitsRemaining(ResourceCategory::Book) == 1);
    CHECK(*b.spendRemaining(ResourceCategory::Book) == Money::of(100));
    CHECK(!b.unitsRemaining(ResourceCategory::ElectronicResource).has_value());

    CHECK_THROWS(b.commit(ResourceCategory::Book, 2, Money::of(10)), QuotaExceededError);
    CHECK_THROWS(b.commit(ResourceCategory::ElectronicResource, 1, Money::of(800)),
                 BudgetExceededError);
    CHECK_THROWS(b.commit(ResourceCategory::ElectronicResource, 0, Money::of(1)),
                 std::invalid_argument);
    CHECK(b.spent() == Money::of(300));  // failed commits changed nothing

    // Q8: Refunding a purchase restores budget and category quota usage.
    b.refund(ResourceCategory::Book, 2, Money::of(150));
    CHECK(b.spent() == Money::of(150));
    CHECK(b.usageFor(ResourceCategory::Book).units == 2);
    CHECK(b.usageFor(ResourceCategory::Book).spent == Money::of(150));
    CHECK(*b.unitsRemaining(ResourceCategory::Book) == 3);
    CHECK(*b.spendRemaining(ResourceCategory::Book) == Money::of(250));

    // Invalid refunds must not mutate budget state.
    CHECK_THROWS(b.refund(ResourceCategory::Book, 0, Money::of(1)),
                 std::invalid_argument);
    CHECK_THROWS(b.refund(ResourceCategory::Book, 1, Money::fromMinor(-1)),
                 std::invalid_argument);
    CHECK_THROWS(b.refund(ResourceCategory::Book, 3, Money::of(1)),
                 std::invalid_argument);
    CHECK_THROWS(b.refund(ResourceCategory::Book, 1, Money::of(999)),
                 std::invalid_argument);
    CHECK(b.spent() == Money::of(150));
    CHECK(b.usageFor(ResourceCategory::Book).units == 2);
    CHECK(b.usageFor(ResourceCategory::Book).spent == Money::of(150));
}

static void testBudgetRollover() {
    Budget current(Money::of(1000));
    current.setQuota(ResourceCategory::Book, {10, Money::of(600)});
    current.setQuota(ResourceCategory::Journal, {3, Money::of(200)});
    current.commit(ResourceCategory::Book, 2, Money::of(250));
    current.commit(ResourceCategory::Journal, 1, Money::of(100));

    // 1000 - 350 = 650 unspent; 50% carries forward as 325.
    Budget next = current.rollover(50);
    CHECK(next.total() == Money::of(325));
    CHECK(next.spent() == Money::of(0));
    CHECK(next.remaining() == Money::of(325));
    CHECK(next.usageFor(ResourceCategory::Book).units == 0);
    CHECK(next.usageFor(ResourceCategory::Book).spent == Money::of(0));
    CHECK(next.usageFor(ResourceCategory::Journal).units == 0);
    CHECK(next.quotaFor(ResourceCategory::Book)->maxUnits == 10);
    CHECK(next.quotaFor(ResourceCategory::Book)->maxSpend == Money::of(600));
    CHECK(next.quotaFor(ResourceCategory::Journal)->maxUnits == 3);
    CHECK(next.quotaFor(ResourceCategory::Journal)->maxSpend == Money::of(200));

    // The source budget remains unchanged.
    CHECK(current.total() == Money::of(1000));
    CHECK(current.spent() == Money::of(350));
    CHECK(current.remaining() == Money::of(650));
    CHECK(current.usageFor(ResourceCategory::Book).units == 2);

    CHECK(current.rollover(0).total() == Money::of(0));
    CHECK(current.rollover(100).total() == Money::of(650));

    // Fractional minor units are rounded down.
    Budget fractional(Money::fromMinor(3));
    CHECK(fractional.rollover(50).total() == Money::fromMinor(1));

    Budget fullySpent(Money::of(100));
    fullySpent.commit(ResourceCategory::Book, 1, Money::of(100));
    CHECK(fullySpent.rollover(100).total() == Money::of(0));

    CHECK_THROWS(current.rollover(-1), std::invalid_argument);
    CHECK_THROWS(current.rollover(101), std::invalid_argument);
}

static void testJournalBudget() {
    Budget b(Money::of(2000));
    b.setQuota(ResourceCategory::Journal, {4, Money::of(800)});

    CHECK(b.check(ResourceCategory::Journal, 2, Money::of(500)).empty());
    CHECK(!b.check(ResourceCategory::Journal, 5, Money::of(100)).empty());
    CHECK(!b.check(ResourceCategory::Journal, 1, Money::of(801)).empty());

    b.commit(ResourceCategory::Journal, 2, Money::of(500));
    CHECK(b.usageFor(ResourceCategory::Journal).units == 2);
    CHECK(b.usageFor(ResourceCategory::Journal).spent == Money::of(500));

    std::ostringstream os;
    b.print(os);
    CHECK(os.str().find("Journal") != std::string::npos);
}

static void testAcquisition() {
    Catalog c;
    c.emplace<Book>("B1", "Book", std::vector<std::string>{"A"}, "i", "P", 2020,
                    Money::of(100));
    c.emplace<ElectronicResource>("R1", "DB", "P", 2026, Money::of(10), "url",
                                  LicenseModel::AnnualSubscription, Money::of(50));
    Budget b(Money::of(500));
    b.setQuota(ResourceCategory::Book, {3, Money::of(1000)});
    AcquisitionManager acq(c, b);

    CHECK(acq.quote("R1", 5) == Money::of(100));
    std::string why;
    CHECK(acq.canPurchase("B1", 3, &why) && why.empty());
    CHECK(!acq.canPurchase("B1", 4, &why) && !why.empty());
    CHECK(!acq.canPurchase("nope", 1, &why));

    const auto& rec = acq.purchase("B1", 2);
    CHECK(rec.approved && rec.cost == Money::of(200) && rec.orderNo == 1);
    CHECK(c.holdings("B1") == 2);

    CHECK_THROWS(acq.purchase("B1", 2), QuotaExceededError);
    CHECK_THROWS(acq.purchase("nope", 1), NotFoundError);
    CHECK(acq.history().size() == 1);  // exceptions don't record

    auto res = acq.processBatch({{"R1", 10}, {"R1", 100}, {"B1", 1}, {"zzz", 1}, {"B1", 0}});
    CHECK(res.size() == 5);
    CHECK(res[0].approved && res[0].cost == Money::of(150));
    CHECK(!res[1].approved);  // 1050 > remaining 150
    CHECK(res[2].approved);
    CHECK(!res[3].approved && res[3].reason.find("not found") != std::string::npos);
    CHECK(!res[4].approved);
    CHECK(acq.totalSpent() == Money::of(450));
    CHECK(b.spent() == acq.totalSpent());
    CHECK(c.holdings("R1") == 10 && c.holdings("B1") == 3);
    CHECK(acq.history().size() == 6);
}


static void testTaxes() {
    Catalog c;
    c.emplace<Book>("TB1", "Taxable Print Book",
                    std::vector<std::string>{"Author"}, "ISBN-TB1", "Press",
                    2025, Money::of(100));
    c.emplace<ElectronicResource>(
        "TE1", "Taxable Electronic Resource", "Publisher", 2026,
        Money::of(100), "https://example.com",
        LicenseModel::AnnualSubscription, Money::of(50));

    Budget b(Money::of(1000));
    b.setQuota(ResourceCategory::Book, {5, Money::of(1000)});
    b.setQuota(ResourceCategory::ElectronicResource, {5, Money::of(1000)});

    AcquisitionManager acq(c, b);
    acq.setTaxRates({10, 5});

    // Quotes preserve the pre-tax API and expose the tax-inclusive price.
    CHECK(acq.quote("TB1", 1) == Money::of(100));
    CHECK(acq.quotePostTax("TB1", 1) == Money::of(110));
    CHECK(acq.quote("TE1", 1) == Money::of(150));
    CHECK(acq.quotePostTax("TE1", 1) == Money::of(157, 50));

    // Tax-inclusive costs are recorded and used for budget accounting.
    const auto& printOrder = acq.purchase("TB1", 2);
    CHECK(printOrder.approved);
    CHECK(printOrder.cost == Money::of(200));
    CHECK(printOrder.postTaxCost == Money::of(220));

    const auto& electronicOrder = acq.purchase("TE1", 2);
    CHECK(electronicOrder.approved);
    CHECK(electronicOrder.cost == Money::of(250));
    CHECK(electronicOrder.postTaxCost == Money::of(262, 50));
    CHECK(acq.totalSpent() == Money::of(482, 50));
    CHECK(b.spent() == Money::of(482, 50));

    // A tax-inclusive cost that exceeds the remaining budget is rejected.
    Catalog c2;
    c2.emplace<Book>("QB1", "Quota Book",
                     std::vector<std::string>{"Author"}, "ISBN-QB1", "Press",
                     2025, Money::of(100));
    Budget b2(Money::of(105));
    b2.setQuota(ResourceCategory::Book, {2, Money::of(1000)});
    AcquisitionManager quotaAcq(c2, b2);
    quotaAcq.setTaxRates({10, 0});

    std::string reason;
    CHECK(!quotaAcq.canPurchase("QB1", 1, &reason));
    CHECK(!reason.empty());
    auto rejected = quotaAcq.processBatch({{"QB1", 1}});
    CHECK(rejected.size() == 1);
    CHECK(!rejected[0].approved);
    CHECK(rejected[0].cost == Money::of(100));
    CHECK(rejected[0].postTaxCost == Money::of(110));
    CHECK(b2.spent() == Money::of(0));

    // Reports contain pre-tax and post-tax order costs and totals.
    std::ostringstream report;
    acq.printReport(report);
    CHECK(report.str().find("pre-tax") != std::string::npos);
    CHECK(report.str().find("post-tax") != std::string::npos);
    CHECK(report.str().find("Total pre-tax: 450.00") != std::string::npos);
    CHECK(report.str().find("Total post-tax: 482.50") != std::string::npos);

    // Invalid tax rates are rejected.
    CHECK_THROWS(acq.setTaxRates({-1, 5}), std::invalid_argument);
    CHECK_THROWS(acq.setTaxRates({5, 101}), std::invalid_argument);
}

static void testTitleLimits() {
    Catalog c;
    c.emplace<Book>("Q7B1", "Title One", std::vector<std::string>{"Author"},
                    "ISBN-Q7B1", "Press", 2025, Money::of(10));
    c.emplace<Book>("Q7B2", "Title Two", std::vector<std::string>{"Author"},
                    "ISBN-Q7B2", "Press", 2025, Money::of(10));
    c.emplace<Book>("Q7B3", "Title Three", std::vector<std::string>{"Author"},
                    "ISBN-Q7B3", "Press", 2025, Money::of(10));
    c.emplace<EBook>(
        "Q7E1", "Electronic Title", std::vector<std::string>{"Author"},
        "ISBN-Q7E1", "Press", 2025, Money::of(10), "url",
        EBookFormat::PDF, false, LicenseModel::Perpetual);

    Budget b(Money::of(1000));
    AcquisitionManager acq(c, b);
    acq.setTitleLimit(ResourceCategory::Book, 2);
    acq.setTitleLimit(ResourceCategory::EBook, 1);

    CHECK(acq.titleLimit(ResourceCategory::Book).value() == 2);
    CHECK(acq.titlesPurchased(ResourceCategory::Book) == 0);

    acq.purchase("Q7B1", 3);
    acq.purchase("Q7B1", 1);  // Repeat purchase: same title slot.
    acq.purchase("Q7B2", 1);
    CHECK(acq.titlesPurchased(ResourceCategory::Book) == 2);
    CHECK(c.holdings("Q7B1") == 4);

    std::string reason;
    CHECK(!acq.canPurchase("Q7B3", 1, &reason));
    CHECK(reason.find("title limit exceeded") != std::string::npos);

    const Money spentBefore = b.spent();
    const int holdingsBefore = c.holdings("Q7B3");
    CHECK_THROWS(acq.purchase("Q7B3", 1), QuotaExceededError);
    CHECK(b.spent() == spentBefore);
    CHECK(c.holdings("Q7B3") == holdingsBefore);

    // A different category has its own independent title limit.
    acq.purchase("Q7E1", 1);
    CHECK(acq.titlesPurchased(ResourceCategory::EBook) == 1);
    CHECK(acq.titlesPurchased(ResourceCategory::Book) == 2);

    // The batch must enforce the title limit as each request is processed.
    Catalog c2;
    c2.emplace<Book>("B1", "Batch One", std::vector<std::string>{"Author"},
                     "ISBN-B1", "Press", 2025, Money::of(10));
    c2.emplace<Book>("B2", "Batch Two", std::vector<std::string>{"Author"},
                     "ISBN-B2", "Press", 2025, Money::of(10));
    Budget b2(Money::of(1000));
    AcquisitionManager batchAcq(c2, b2);
    batchAcq.setTitleLimit(ResourceCategory::Book, 1);

    const auto results = batchAcq.processBatch({{"B1", 1}, {"B2", 1}});
    CHECK(results.size() == 2);
    CHECK(results[0].approved);
    CHECK(!results[1].approved);
    CHECK(batchAcq.titlesPurchased(ResourceCategory::Book) == 1);
    CHECK(c2.holdings("B2") == 0);

    batchAcq.removeTitleLimit(ResourceCategory::Book);
    CHECK(!batchAcq.titleLimit(ResourceCategory::Book).has_value());
    CHECK(batchAcq.canPurchase("B2", 1));
}


static void testAllOrNothingBatch() {
    // Q11: Successful all-or-nothing batch commits every request.
    Catalog c;
    c.emplace<Book>("AON1", "Atomic One", std::vector<std::string>{"Author"},
                    "ISBN-AON1", "Press", 2026, Money::of(100));
    c.emplace<Book>("AON2", "Atomic Two", std::vector<std::string>{"Author"},
                    "ISBN-AON2", "Press", 2026, Money::of(100));

    Budget b(Money::of(300));
    AcquisitionManager acq(c, b);

    const auto successful =
        acq.processBatch({{"AON1", 1}, {"AON2", 1}}, true);
    CHECK(successful.size() == 2);
    CHECK(successful[0].approved && successful[1].approved);
    CHECK(b.spent() == Money::of(200));
    CHECK(c.holdings("AON1") == 1 && c.holdings("AON2") == 1);

    // A later overall-budget failure rejects every request without buying.
    Catalog c2;
    c2.emplace<Book>("AON3", "Budget One", std::vector<std::string>{"Author"},
                     "ISBN-AON3", "Press", 2026, Money::of(100));
    c2.emplace<Book>("AON4", "Budget Two", std::vector<std::string>{"Author"},
                     "ISBN-AON4", "Press", 2026, Money::of(100));
    Budget b2(Money::of(150));
    AcquisitionManager acq2(c2, b2);

    const auto rejected =
        acq2.processBatch({{"AON3", 1}, {"AON4", 1}}, true);
    CHECK(rejected.size() == 2);
    CHECK(!rejected[0].approved && !rejected[1].approved);
    CHECK(rejected[1].reason.find("overall budget exceeded") !=
          std::string::npos);
    CHECK(rejected[0].reason.find("batch aborted") != std::string::npos);
    CHECK(b2.spent() == Money::of(0));
    CHECK(c2.holdings("AON3") == 0 && c2.holdings("AON4") == 0);

    // A title-limit failure also rolls back earlier valid requests.
    Catalog c3;
    c3.emplace<Book>("AON5", "Title One", std::vector<std::string>{"Author"},
                     "ISBN-AON5", "Press", 2026, Money::of(10));
    c3.emplace<Book>("AON6", "Title Two", std::vector<std::string>{"Author"},
                     "ISBN-AON6", "Press", 2026, Money::of(10));
    Budget b3(Money::of(100));
    AcquisitionManager acq3(c3, b3);
    acq3.setTitleLimit(ResourceCategory::Book, 1);

    const auto titleRejected =
        acq3.processBatch({{"AON5", 1}, {"AON6", 1}}, true);
    CHECK(titleRejected.size() == 2);
    CHECK(!titleRejected[0].approved && !titleRejected[1].approved);
    CHECK(titleRejected[1].reason.find("title limit exceeded") !=
          std::string::npos);
    CHECK(b3.spent() == Money::of(0));
    CHECK(c3.holdings("AON5") == 0 && c3.holdings("AON6") == 0);
    CHECK(acq3.titlesPurchased(ResourceCategory::Book) == 0);

    // An unknown department prevents all purchases in the batch.
    Catalog c4;
    c4.emplace<Book>("AON7", "Department One", std::vector<std::string>{"Author"},
                     "ISBN-AON7", "Press", 2026, Money::of(10));
    Budget general(Money::of(100));
    Budget physics(Money::of(100));
    AcquisitionManager acq4(c4, general);
    acq4.addDepartment("Physics", physics);

    const auto departmentRejected = acq4.processBatch(
        {{"AON7", 1, "Physics"}, {"AON7", 1, "Chemistry"}}, true);
    CHECK(departmentRejected.size() == 2);
    CHECK(!departmentRejected[0].approved &&
          !departmentRejected[1].approved);
    CHECK(departmentRejected[1].reason.find("unknown department") !=
          std::string::npos);
    CHECK(general.spent() == Money::of(0));
    CHECK(physics.spent() == Money::of(0));
    CHECK(c4.holdings("AON7") == 0);

    CHECK(acq4.processBatch({}, true).empty());
}

static void testCancellation() {
    // Q8: Cancellation refunds the post-tax cost and restores holdings/quota.
    Catalog c;
    c.emplace<Book>("C1", "Cancellation Book", std::vector<std::string>{"Author"},
                    "ISBN-C1", "Press", 2026, Money::of(100));
    c.emplace<Book>("C2", "Second Book", std::vector<std::string>{"Author"},
                    "ISBN-C2", "Press", 2026, Money::of(50));

    Budget b(Money::of(1000));
    b.setQuota(ResourceCategory::Book, {10, Money::of(900)});
    AcquisitionManager acq(c, b);
    acq.setTaxRates({10, 0});
    acq.setTitleLimit(ResourceCategory::Book, 1);

    const auto& first = acq.purchase("C1", 2);
    const int originalOrder = first.orderNo;
    CHECK(first.postTaxCost == Money::of(220));
    CHECK(b.spent() == Money::of(220));
    CHECK(b.usageFor(ResourceCategory::Book).units == 2);
    CHECK(c.holdings("C1") == 2);
    CHECK(acq.titlesPurchased(ResourceCategory::Book) == 1);

    // Repeated purchases of a title share the same title-limit slot.
    const auto& second = acq.purchase("C1", 1);
    const int secondOrder = second.orderNo;
    CHECK(b.spent() == Money::of(330));
    CHECK(c.holdings("C1") == 3);

    const auto& cancellation = acq.cancel(originalOrder);
    CHECK(cancellation.type == RecordType::Cancellation);
    CHECK(cancellation.originalOrderNo == originalOrder);
    CHECK(cancellation.orderNo != originalOrder);
    CHECK(cancellation.resourceId == "C1");
    CHECK(acq.history().size() == 3);
    CHECK(acq.history()[0].type == RecordType::Purchase);
    CHECK(acq.history()[0].orderNo == originalOrder);
    CHECK(c.holdings("C1") == 1);
    CHECK(b.spent() == Money::of(110));
    CHECK(b.usageFor(ResourceCategory::Book).units == 1);
    CHECK(b.usageFor(ResourceCategory::Book).spent == Money::of(110));
    CHECK(*b.unitsRemaining(ResourceCategory::Book) == 9);
    CHECK(*b.spendRemaining(ResourceCategory::Book) == Money::of(790));
    CHECK(acq.totalSpent() == Money::of(110));
    CHECK(acq.titlesPurchased(ResourceCategory::Book) == 1);

    // Duplicate cancellation and unknown/rejected orders are invalid.
    CHECK_THROWS(acq.cancel(originalOrder), std::invalid_argument);
    CHECK_THROWS(acq.cancel(999), std::invalid_argument);
    const auto rejected = acq.processBatch({{"C2", 100}});
    CHECK(rejected.size() == 1 && !rejected[0].approved);
    CHECK_THROWS(acq.cancel(rejected[0].orderNo), std::invalid_argument);

    // Cancelling the last active purchase frees the title slot.
    acq.cancel(secondOrder);
    CHECK(c.holdings("C1") == 0);
    CHECK(b.spent() == Money::of(0));
    CHECK(acq.totalSpent() == Money::of(0));
    CHECK(acq.titlesPurchased(ResourceCategory::Book) == 0);
    CHECK(acq.canPurchase("C2", 1));

    std::ostringstream report;
    acq.printReport(report);
    CHECK(report.str().find("CANCELLED") != std::string::npos);
    CHECK(report.str().find("original order #") != std::string::npos);
    CHECK(report.str().find("Total spent: 0.00") != std::string::npos);
}

static void testDepartmentBudgets() {
    // Q9: Departments have independent budgets and category quotas.
    Catalog c;
    c.emplace<Book>("D1", "Department Book", std::vector<std::string>{"Author"},
                    "ISBN-D1", "Press", 2026, Money::of(100));

    Budget generalBudget(Money::of(1000));
    Budget csBudget(Money::of(250));
    Budget physicsBudget(Money::of(500));
    csBudget.setQuota(ResourceCategory::Book, {2, Money::of(200)});
    physicsBudget.setQuota(ResourceCategory::Book, {4, Money::of(400)});

    AcquisitionManager acq(c, generalBudget);
    acq.addDepartment("Computer Science", csBudget);
    acq.addDepartment("Physics", physicsBudget);

    CHECK(acq.canPurchase("D1", 2, "Computer Science"));
    CHECK(acq.canPurchase("D1", 3, "Physics"));
    CHECK(!acq.canPurchase("D1", 3, "Computer Science"));
    CHECK(!acq.canPurchase("D1", 1, "Chemistry"));

    const auto& csOrder = acq.purchase("D1", 2, "Computer Science");
    const int csOrderNo = csOrder.orderNo;
    CHECK(csOrder.department == "Computer Science");
    CHECK(csBudget.spent() == Money::of(200));
    CHECK(physicsBudget.spent() == Money::of(0));
    CHECK(generalBudget.spent() == Money::of(0));
    CHECK(csBudget.usageFor(ResourceCategory::Book).units == 2);

    const auto batch = acq.processBatch({
        {"D1", 1, "Physics"},
        {"D1", 1, "Chemistry"}
    });
    CHECK(batch.size() == 2);
    CHECK(batch[0].approved);
    CHECK(batch[0].department == "Physics");
    CHECK(!batch[1].approved);
    CHECK(batch[1].department == "Chemistry");
    CHECK(physicsBudget.spent() == Money::of(100));
    CHECK(generalBudget.spent() == Money::of(0));

    const auto& cancellation = acq.cancel(csOrderNo);
    CHECK(cancellation.type == RecordType::Cancellation);
    CHECK(cancellation.department == "Computer Science");
    CHECK(csBudget.spent() == Money::of(0));
    CHECK(physicsBudget.spent() == Money::of(100));
    CHECK(generalBudget.spent() == Money::of(0));
    CHECK(c.holdings("D1") == 1);

    std::ostringstream report;
    acq.printReport(report);
    CHECK(report.str().find("Computer Science") != std::string::npos);
    CHECK(report.str().find("Physics") != std::string::npos);

    CHECK_THROWS(acq.addDepartment("", generalBudget), std::invalid_argument);
    CHECK_THROWS(acq.addDepartment("Physics", generalBudget),
                 std::invalid_argument);

    // Legacy purchase calls continue to use the General budget.
    Catalog legacyCatalog;
    legacyCatalog.emplace<Book>(
        "LEGACY", "Legacy Department Book", std::vector<std::string>{"Author"},
        "ISBN-LEGACY", "Press", 2026, Money::of(50));
    Budget legacyBudget(Money::of(200));
    AcquisitionManager legacyAcq(legacyCatalog, legacyBudget);
    const auto& legacyOrder = legacyAcq.purchase("LEGACY", 1);
    CHECK(legacyOrder.department == "General");
    CHECK(legacyBudget.spent() == Money::of(50));
}


static void testVendorsQ12() {
    Catalog catalog;
    catalog.emplace<Book>("V1", "Vendor Book", std::vector<std::string>{"Author"},
                          "ISBN-V1", "Press", 2026, Money::of(100));
    catalog.emplace<Book>("V2", "Vendor Hardcover", std::vector<std::string>{"Author"},
                          "ISBN-V2", "Press", 2026, Money::of(100), 1,
                          Binding::Hardcover);

    Budget budget(Money::of(2000));
    AcquisitionManager acq(catalog, budget);
    acq.setTaxRates({10, 0});
    acq.addVendorOffer("V1", "Vendor A", Money::of(90));
    acq.addVendorOffer("V1", "Vendor B", Money::of(75));

    CHECK(acq.vendorOffers("V1").size() == 2);
    CHECK(acq.quote("V1", 2) == Money::of(150));
    CHECK(acq.quotePostTax("V1", 2) == Money::of(165));
    CHECK(acq.canPurchase("V1", 2));

    const auto& order = acq.purchase("V1", 2);
    CHECK(order.approved);
    CHECK(order.cost == Money::of(150));
    CHECK(order.postTaxCost == Money::of(165));
    CHECK(order.vendor == "Vendor B");
    CHECK(budget.spent() == Money::of(165));

    std::ostringstream report;
    acq.printReport(report);
    CHECK(report.str().find("[Vendor: Vendor B]") != std::string::npos);

    const auto& cancellation = acq.cancel(order.orderNo);
    CHECK(cancellation.vendor == "Vendor B");
    CHECK(budget.spent() == Money::of(0));

    // A vendor offer preserves hardcover and bulk pricing.
    acq.addVendorOffer("V2", "Paperback Price Vendor", Money::of(50));
    CHECK(acq.quote("V2", 1) == Money::of(60));
    CHECK(acq.quote("V2", 10) == Money::of(540));

    // Re-registering a vendor updates its offer instead of duplicating it.
    acq.addVendorOffer("V1", "Vendor B", Money::of(80));
    CHECK(acq.vendorOffers("V1").size() == 2);
    CHECK(acq.quote("V1", 1) == Money::of(80));

    CHECK_THROWS(acq.addVendorOffer("V1", "", Money::of(1)),
                 std::invalid_argument);
    CHECK_THROWS(acq.addVendorOffer("V1", "Invalid", Money::fromMinor(-1)),
                 std::invalid_argument);
    CHECK_THROWS(acq.addVendorOffer("MISSING", "Vendor", Money::of(1)),
                 NotFoundError);

    // The selected vendor also applies to batch simulation and purchase records.
    Catalog batchCatalog;
    batchCatalog.emplace<Book>("VB1", "Batch Vendor Book",
                               std::vector<std::string>{"Author"},
                               "ISBN-VB1", "Press", 2026, Money::of(100));
    Budget batchBudget(Money::of(100));
    AcquisitionManager batchAcq(batchCatalog, batchBudget);
    batchAcq.addVendorOffer("VB1", "Low Cost", Money::of(40));
    const auto batch = batchAcq.processBatch({{"VB1", 2}}, true);
    CHECK(batch.size() == 1 && batch[0].approved);
    CHECK(batch[0].vendor == "Low Cost");
    CHECK(batchBudget.spent() == Money::of(80));
    CHECK(batchCatalog.holdings("VB1") == 2);

    // Rejected sequential requests retain the evaluated vendor and quote.
    const auto rejectedBatch = batchAcq.processBatch({{"VB1", 1}});
    CHECK(rejectedBatch.size() == 1 && !rejectedBatch[0].approved);
    CHECK(rejectedBatch[0].cost == Money::of(40));
    CHECK(rejectedBatch[0].vendor == "Low Cost");
    CHECK(batchBudget.spent() == Money::of(80));
    CHECK(batchCatalog.holdings("VB1") == 2);

    // Public alternative-price calculations reject negative prices.
    CHECK_THROWS(catalog.get("V2").costForUnitPrice(
                     1, Money::fromMinor(-1)),
                 std::invalid_argument);

    Journal negativePriceJournal(
        "NEG-J", "Negative Price Test", "ISSN-NEG", 12, "Press", 2026,
        Money::of(10));
    CHECK_THROWS(negativePriceJournal.costForUnitPrice(
                     1, Money::fromMinor(-1)),
                 std::invalid_argument);

    // Existing resources without offers retain their original pricing.
    Catalog legacyCatalog;
    legacyCatalog.emplace<Book>("LEGACY-V", "Legacy Vendor Book",
                                std::vector<std::string>{"Author"},
                                "ISBN-LV", "Press", 2026, Money::of(25));
    Budget legacyBudget(Money::of(100));
    AcquisitionManager legacyAcq(legacyCatalog, legacyBudget);
    CHECK(legacyAcq.quote("LEGACY-V", 2) == Money::of(50));
    CHECK(legacyAcq.purchase("LEGACY-V", 2).vendor.empty());
}

int main() {
    testMoney();
    testResourcesAndCost();
    testCatalog();
    testLendingQ14();
    testBudget();
    testBudgetRollover();
    testJournalBudget();
    testAcquisition();
    testTaxes();
    testTitleLimits();
    testAllOrNothingBatch();
    testCancellation();
    testDepartmentBudgets();
    testVendorsQ12();
    std::cout << (g_checks - g_failures) << "/" << g_checks << " checks passed\n";
    return g_failures == 0 ? 0 : 1;
}
