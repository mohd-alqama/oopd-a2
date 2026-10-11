// Minimal self-contained test runner (no external framework needed).

#include <cassert>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "bookmgmt/bookmgmt.h"

using namespace bookmgmt;

template <typename ExceptionType, typename Callable>
static void assertThrows(Callable&& callable) {
    bool thrown = false;
    try {
        callable();
    } catch (const ExceptionType&) {
        thrown = true;
    } catch (...) {
    }
    assert(thrown);
}


static void testMoney() {
    assert(Money::of(12, 5).toString() == "12.05");
    assert(Money::of(-3, 50).toString() == "-3.50");
    assert(Money::fromMinor(7).toString() == "0.07");
    assert(Money::of(10) + Money::of(0, 50) == Money::fromMinor(1050));
    assert(Money::of(3) * 4 == Money::of(12));
    assert(Money::of(1) < Money::of(2));
    assertThrows<std::invalid_argument>([&]() { (void)(Money::of(1, 100)); });

    // Q15: currency-aware money operations.
    const Money usd = Money::of(10, 50, "USD");
    const Money usdOther = Money::of(2, 25, "USD");
    const Money eur = Money::of(10, 50, "EUR");
    assert(Money::of(1).currencyCode() == "INR");
    assert(usd.currencyCode() == "USD");
    assert(Money::fromMinor(1050, "USD").currencyCode() == "USD");
    assert((usd + usdOther) == Money::of(12, 75, "USD"));
    assert((usd - usdOther) == Money::of(8, 25, "USD"));
    assert((usd * 2).currencyCode() == "USD");
    assertThrows<std::invalid_argument>([&]() { (void)(usd + eur); });
    assertThrows<std::invalid_argument>([&]() { (void)(usd - eur); });
    assertThrows<std::invalid_argument>([&]() { (void)(usd == eur); });
    assertThrows<std::invalid_argument>([&]() { (void)(usd != eur); });
    assertThrows<std::invalid_argument>([&]() { (void)(usd < eur); });
    assertThrows<std::invalid_argument>([&]() { (void)(usd <= eur); });
    assertThrows<std::invalid_argument>([&]() { (void)(usd > eur); });
    assertThrows<std::invalid_argument>([&]() { (void)(usd >= eur); });
    assertThrows<std::invalid_argument>([&]() { (void)(Money::of(1, 0, "")); });
}

static void testResourcesAndCost() {
    Book b("B1", "T", {"A", "B", "C"}, "isbn", "P", 2020, Money::of(100));
    assert(b.category() == ResourceCategory::Book);
    assert(!b.isDigital());
    assert(b.costFor(3) == Money::of(300));
    assertThrows<std::invalid_argument>([&]() { (void)(b.costFor(0)); });
    assert(joinAuthors(b.authors()) == "A, B and C");

    // Q4: Hardcover books cost 20% more than their listed unit price.
    Book hardcover("B-HC", "Hardcover Test", {"Author"}, "isbn-hc",
                   "Publisher", 2026, Money::of(100),
                   1, Binding::Hardcover);
    assert(hardcover.costFor(1) == Money::of(120));
    assert(hardcover.costFor(3) == Money::of(360));
    assert(hardcover.unitPrice() == Money::of(100));
    assertThrows<std::invalid_argument>([&]() { (void)(hardcover.costFor(0)); });

    const Resource& hardcoverResource = hardcover;
    assert(hardcoverResource.costFor(2) == Money::of(240));

    // Q5: Bulk discounts for print items, preserving Q4 hardcover pricing.
    Book bulkPaperback("B-BULK", "Bulk Paperback", {"Author"}, "isbn-bulk",
                       "Publisher", 2026, Money::of(100));
    assert(bulkPaperback.costFor(9) == Money::of(900));
    assert(bulkPaperback.costFor(10) == Money::of(900));
    assert(hardcover.costFor(9) == Money::of(1080));
    assert(hardcover.costFor(10) == Money::of(1080));

    // Q1 and Q5: journal bulk discount applies to subscription total.
    Journal bulkJournal("J-BULK", "Bulk Journal", "2222-3333", 12,
                        "Publisher", 2026, Money::of(100), 2);
    assert(bulkJournal.costFor(9) == Money::of(1800));
    assert(bulkJournal.costFor(10) == Money::of(1800));

    // Q5: electronic seats after the 50th cost half price.
    ElectronicResource bulkElectronic(
        "R-BULK", "Bulk Electronic", "Publisher", 2026, Money::of(10),
        "url", LicenseModel::Perpetual, Money::of(100));
    assert(bulkElectronic.costFor(50) == Money::of(600));
    assert(bulkElectronic.costFor(51) == Money::of(605));
    assert(bulkElectronic.costFor(60) == Money::of(650));
    assertThrows<std::invalid_argument>([&]() { (void)(bulkElectronic.costFor(0)); });

    // Q1: Journal subscription pricing and details.
    Journal j("J1", "Science Journal", "1234-5678", 12, "Science Press",
              2025, Money::of(500));

    assert(j.category() == ResourceCategory::Journal);
    assert(j.subscriptionYears() == 1);
    assert(j.issuesPerYear() == 12);
    assert(j.issn() == "1234-5678");
    assert(j.costFor(2) == Money::of(1000));

    Journal multiYear("J2", "Research Journal", "8765-4321", 6,
                      "Research Press", 2024, Money::of(200), 3);
    assert(multiYear.costFor(2) == Money::of(1200));

    assertThrows<std::invalid_argument>([&]() { (void)(Journal("J3", "Invalid Journal", "1111-2222", 12, "Press",
                2025, Money::of(100), 0)); });

    assertThrows<std::invalid_argument>([&]() { (void)(j.costFor(0)); });

    std::ostringstream journalOutput;
    journalOutput << j;
    assert(journalOutput.str().find("ISSN: 1234-5678") != std::string::npos);
    assert(journalOutput.str().find("issues per year: 12") != std::string::npos);
    assert(journalOutput.str().find("subscription years: 1") != std::string::npos);


    ElectronicResource e("R1", "DB", "P", 2026, Money::of(10), "url",
                         LicenseModel::AnnualSubscription, Money::of(100));
    assert(e.isDigital());
    assert(e.costFor(5) == Money::of(150));

    assert(e.category() == ResourceCategory::ElectronicResource);

    // Polymorphism through a base-class reference
    const Resource& r = e;
    assert(r.costFor(1) == Money::of(110));
    std::ostringstream os;
    os << r;
    assert(os.str().find("platform fee: 100.00") != std::string::npos);

    // Q2: EBook metadata, category, inherited pricing and details.
    EBook ebook("EB1", "C++ Fundamentals",
                {"Alice Author", "Bob Writer"},
                "978-1234567890", "Digital Press", 2026,
                Money::of(20), "https://example.com/ebook",
                EBookFormat::EPUB, true,
                LicenseModel::AnnualSubscription, Money::of(50));

    assert(ebook.category() == ResourceCategory::EBook);
    assert(ebook.isDigital());
    assert(ebook.authors().size() == 2);
    assert(ebook.isbn() == "978-1234567890");
    assert(ebook.format() == EBookFormat::EPUB);
    assert(ebook.drmProtected());

    assertThrows<std::invalid_argument>([&]() { (void)(EBook("EB-INVALID", "Invalid Format", {"Author"}, "ISBN",
              "Publisher", 2026, Money::of(10), "url",
              static_cast<EBookFormat>(999), false)); });
    assert(ebook.costFor(5) == Money::of(150));

    std::ostringstream ebookOutput;
    ebookOutput << ebook;
    const std::string ebookText = ebookOutput.str();

    assert(ebookText.find("access url: https://example.com/ebook") !=
          std::string::npos);
    assert(ebookText.find("platform fee: 50.00") != std::string::npos);
    assert(ebookText.find("authors: Alice Author and Bob Writer") !=
          std::string::npos);
    assert(ebookText.find("isbn: 978-1234567890") != std::string::npos);
    assert(ebookText.find("file format: EPUB") != std::string::npos);
    assert(ebookText.find("DRM protected: yes") != std::string::npos);

    assert(ebookText.find("access url:") < ebookText.find("authors:"));

    assertThrows<std::invalid_argument>([&]() { (void)(Book("", "T", {}, "", "", 2000, Money::of(1))); });
    assertThrows<std::invalid_argument>([&]() { (void)(Book("B", "T", {}, "", "", 2000, Money::fromMinor(-1))); });

    // Q3: AudioBook inherits digital access and seat-based licensing.
    AudioBook audio("AB1", "C++ Audio Guide", "Alex Narrator", 240,
                    "Digital Press", 2026, Money::of(20),
                    "https://example.com/audio",
                    LicenseModel::AnnualSubscription, Money::of(50));

    assert(audio.category() == ResourceCategory::AudioBook);
    assert(audio.isDigital());
    assert(audio.narrator() == "Alex Narrator");
    assert(audio.durationMinutes() == 240);
    assert(audio.costFor(3) == Money::of(110));

    std::ostringstream audioOutput;
    audioOutput << audio;
    const std::string audioText = audioOutput.str();
    assert(audioText.find("narrator: Alex Narrator") != std::string::npos);
    assert(audioText.find("duration (minutes): 240") != std::string::npos);
    assert(audioText.find("access url: https://example.com/audio") !=
          std::string::npos);

    assertThrows<std::invalid_argument>([&]() { (void)(AudioBook("AB2", "Invalid Audio", "Narrator", 0, "Press", 2026,
                  Money::of(20), "https://example.com/audio")); });

    // Q3: Thesis inherits directly from Resource and is free by default.
    Thesis thesis("T1", "Sample Thesis", "Example University", "M.Tech",
                  "Dr. Supervisor", "University Press", 2025);

    assert(thesis.category() == ResourceCategory::Thesis);
    assert(!thesis.isDigital());
    assert(thesis.university() == "Example University");
    assert(thesis.degree() == "M.Tech");
    assert(thesis.supervisor() == "Dr. Supervisor");
    assert(thesis.costFor(2) == Money::of(0));

    std::ostringstream thesisOutput;
    thesisOutput << thesis;
    const std::string thesisText = thesisOutput.str();
    assert(thesisText.find("university: Example University") != std::string::npos);
    assert(thesisText.find("degree: M.Tech") != std::string::npos);
    assert(thesisText.find("supervisor: Dr. Supervisor") != std::string::npos);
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

    assert(c.size() == 4);
    assert(c.contains("B1"));
    assert(c.find("nope") == nullptr);
    assertThrows<NotFoundError>([&]() { (void)(c.get("nope")); });
    assertThrows<DuplicateIdError>([&]() { (void)(c.emplace<Book>("B1", "dup", std::vector<std::string>{}, "", "", 1,
                                 Money::of(1))); });

    assert(c.searchTitle("clean").size() == 2);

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
    assert(authorResults.size() == 2);
    assert(authorResults[0]->id() == "B3");
    assert(authorResults[1]->id() == "EB2");
    assert(searchCatalog.searchAuthor("missing author").empty());
    assert(searchCatalog.searchAuthor("").empty());

    const auto isbnResults = searchCatalog.searchIdentifier("978-OLD");
    assert(isbnResults.size() == 1);
    assert(isbnResults[0]->id() == "B3");
    assert(searchCatalog.searchIdentifier("978-OLD").size() == 1);
    assert(searchCatalog.searchIdentifier("2049-3630").size() == 1);
    assert(searchCatalog.searchIdentifier("not-an-identifier").empty());
    assert(searchCatalog.searchIdentifier("").empty());

    const auto yearResults = searchCatalog.searchYearRange(2010, 2022);
    assert(yearResults.size() == 2);
    assert(yearResults[0]->id() == "EB2");
    assert(yearResults[1]->id() == "J13");
    assert(searchCatalog.searchYearRange(1999, 1999).size() == 1);
    assert(searchCatalog.searchYearRange(2030, 2040).empty());
    assertThrows<std::invalid_argument>([&]() { (void)(searchCatalog.searchYearRange(2022, 2010)); });
    assert(c.byCategory(ResourceCategory::ElectronicResource).size() == 1);
    assert(c.byCategory(ResourceCategory::EBook).size() == 1);
    assert(c.where([](const Resource& r) { return r.isDigital(); }).size() == 2);

    assert(c.holdings("B1") == 0);
    c.addHoldings("B1", 3);
    assert(c.holdings("B1") == 3);
    assertThrows<std::invalid_argument>([&]() { (void)(c.addHoldings("B1", -5)); });

    c.remove("R1");
    assert(c.size() == 3);
    assertThrows<NotFoundError>([&]() { (void)(c.remove("R1")); });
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
    assert(catalog.availableCopies("L-B") == 2);
    catalog.borrowCopy("L-B", "P1");
    catalog.borrowCopy("L-B", "P2");
    assert(catalog.borrowedCopies("L-B") == 2);
    assert(catalog.availableCopies("L-B") == 0);
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.borrowCopy("L-B", "P3")); });
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.borrowCopy("L-B", "P1")); });
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.returnCopy("L-B", "P3")); });
    catalog.returnCopy("L-B", "P1");
    assert(catalog.availableCopies("L-B") == 1);
    assert(catalog.borrowedCopies("L-B") == 1);
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.borrowCopy("L-B", "")); });
    assertThrows<NotFoundError>([&]() { (void)(catalog.borrowCopy("missing", "P1")); });
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.borrowCopy("L-EB", "P1")); });
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.openSession("L-B", "P1")); });

    catalog.borrowCopy("L-J", "P4");
    assert(catalog.availableCopies("L-J") == 0);
    catalog.returnCopy("L-J", "P4");

    assert(catalog.availableSeats("L-EB") == 2);
    catalog.openSession("L-EB", "P1");
    catalog.openSession("L-EB", "P2");
    assert(catalog.activeSessions("L-EB") == 2);
    assert(catalog.availableSeats("L-EB") == 0);
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.openSession("L-EB", "P3")); });
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.openSession("L-EB", "P1")); });
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.closeSession("L-EB", "P3")); });
    catalog.closeSession("L-EB", "P1");
    assert(catalog.activeSessions("L-EB") == 1);
    assert(catalog.availableSeats("L-EB") == 1);
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.openSession("L-EB", "")); });
    assertThrows<NotFoundError>([&]() { (void)(catalog.openSession("missing", "P1")); });
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.closeSession("L-B", "P2")); });
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.availableSeats("L-B")); });
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.availableCopies("L-EB")); });
}

static void testBudget() {
    Budget b(Money::of(1000));

    b.setQuota(ResourceCategory::Book, {5, Money::of(400)});

    assert(b.check(ResourceCategory::Book, 2, Money::of(200)).empty());
    assert(!b.check(ResourceCategory::Book, 6, Money::of(10)).empty());   // units
    assert(!b.check(ResourceCategory::Book, 1, Money::of(401)).empty());  // spend
    assert(!b.check(ResourceCategory::ElectronicResource, 1, Money::of(1001)).empty());  // overall
    assert(b.check(ResourceCategory::ElectronicResource, 1, Money::of(900)).empty());    // no quota

    // Q2: EBook quota is independent of the electronic-resource quota.
    Budget ebookBudget(Money::of(1000));
    ebookBudget.setQuota(ResourceCategory::ElectronicResource, {5, Money::of(400)});
    ebookBudget.setQuota(ResourceCategory::EBook, {2, Money::of(100)});

    assert(ebookBudget.check(ResourceCategory::EBook, 1, Money::of(50)).empty());
    assert(!ebookBudget.check(ResourceCategory::EBook, 3, Money::of(10)).empty());

    ebookBudget.commit(ResourceCategory::EBook, 1, Money::of(50));
    assert(ebookBudget.usageFor(ResourceCategory::EBook).units == 1);
    assert(ebookBudget.usageFor(ResourceCategory::ElectronicResource).units == 0);

    b.commit(ResourceCategory::Book, 4, Money::of(300));
    assert(b.spent() == Money::of(300));
    assert(*b.unitsRemaining(ResourceCategory::Book) == 1);
    assert(*b.spendRemaining(ResourceCategory::Book) == Money::of(100));
    assert(!b.unitsRemaining(ResourceCategory::ElectronicResource).has_value());

    assertThrows<QuotaExceededError>([&]() { (void)(b.commit(ResourceCategory::Book, 2, Money::of(10))); });
    assertThrows<BudgetExceededError>([&]() { (void)(b.commit(ResourceCategory::ElectronicResource, 1, Money::of(800))); });
    assertThrows<std::invalid_argument>([&]() { (void)(b.commit(ResourceCategory::ElectronicResource, 0, Money::of(1))); });
    assert(b.spent() == Money::of(300));  // failed commits changed nothing

    // Q8: Refunding a purchase restores budget and category quota usage.
    b.refund(ResourceCategory::Book, 2, Money::of(150));
    assert(b.spent() == Money::of(150));
    assert(b.usageFor(ResourceCategory::Book).units == 2);
    assert(b.usageFor(ResourceCategory::Book).spent == Money::of(150));
    assert(*b.unitsRemaining(ResourceCategory::Book) == 3);
    assert(*b.spendRemaining(ResourceCategory::Book) == Money::of(250));

    // Invalid refunds must not mutate budget state.
    assertThrows<std::invalid_argument>([&]() { (void)(b.refund(ResourceCategory::Book, 0, Money::of(1))); });
    assertThrows<std::invalid_argument>([&]() { (void)(b.refund(ResourceCategory::Book, 1, Money::fromMinor(-1))); });
    assertThrows<std::invalid_argument>([&]() { (void)(b.refund(ResourceCategory::Book, 3, Money::of(1))); });
    assertThrows<std::invalid_argument>([&]() { (void)(b.refund(ResourceCategory::Book, 1, Money::of(999))); });
    assert(b.spent() == Money::of(150));
    assert(b.usageFor(ResourceCategory::Book).units == 2);
    assert(b.usageFor(ResourceCategory::Book).spent == Money::of(150));
}

static void testBudgetRollover() {
    Budget current(Money::of(1000));
    current.setQuota(ResourceCategory::Book, {10, Money::of(600)});
    current.setQuota(ResourceCategory::Journal, {3, Money::of(200)});
    current.commit(ResourceCategory::Book, 2, Money::of(250));
    current.commit(ResourceCategory::Journal, 1, Money::of(100));

    // 1000 - 350 = 650 unspent; 50% carries forward as 325.
    Budget next = current.rollover(50);
    assert(next.total() == Money::of(325));
    assert(next.spent() == Money::of(0));
    assert(next.remaining() == Money::of(325));
    assert(next.usageFor(ResourceCategory::Book).units == 0);
    assert(next.usageFor(ResourceCategory::Book).spent == Money::of(0));
    assert(next.usageFor(ResourceCategory::Journal).units == 0);
    assert(next.quotaFor(ResourceCategory::Book)->maxUnits == 10);
    assert(next.quotaFor(ResourceCategory::Book)->maxSpend == Money::of(600));
    assert(next.quotaFor(ResourceCategory::Journal)->maxUnits == 3);
    assert(next.quotaFor(ResourceCategory::Journal)->maxSpend == Money::of(200));

    // The source budget remains unchanged.
    assert(current.total() == Money::of(1000));
    assert(current.spent() == Money::of(350));
    assert(current.remaining() == Money::of(650));
    assert(current.usageFor(ResourceCategory::Book).units == 2);

    assert(current.rollover(0).total() == Money::of(0));
    assert(current.rollover(100).total() == Money::of(650));

    // Fractional minor units are rounded down.
    Budget fractional(Money::fromMinor(3));
    assert(fractional.rollover(50).total() == Money::fromMinor(1));

    Budget fullySpent(Money::of(100));
    fullySpent.commit(ResourceCategory::Book, 1, Money::of(100));
    assert(fullySpent.rollover(100).total() == Money::of(0));

    assertThrows<std::invalid_argument>([&]() { (void)(current.rollover(-1)); });
    assertThrows<std::invalid_argument>([&]() { (void)(current.rollover(101)); });
}

static void testJournalBudget() {
    Budget b(Money::of(2000));
    b.setQuota(ResourceCategory::Journal, {4, Money::of(800)});

    assert(b.check(ResourceCategory::Journal, 2, Money::of(500)).empty());
    assert(!b.check(ResourceCategory::Journal, 5, Money::of(100)).empty());
    assert(!b.check(ResourceCategory::Journal, 1, Money::of(801)).empty());

    b.commit(ResourceCategory::Journal, 2, Money::of(500));
    assert(b.usageFor(ResourceCategory::Journal).units == 2);
    assert(b.usageFor(ResourceCategory::Journal).spent == Money::of(500));

    std::ostringstream os;
    b.print(os);
    assert(os.str().find("Journal") != std::string::npos);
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

    assert(acq.quote("R1", 5) == Money::of(100));
    std::string why;
    assert(acq.canPurchase("B1", 3, &why) && why.empty());
    assert(!acq.canPurchase("B1", 4, &why) && !why.empty());
    assert(!acq.canPurchase("nope", 1, &why));

    const auto& rec = acq.purchase("B1", 2);
    assert(rec.approved && rec.cost == Money::of(200) && rec.orderNo == 1);
    assert(c.holdings("B1") == 2);

    assertThrows<QuotaExceededError>([&]() { (void)(acq.purchase("B1", 2)); });
    assertThrows<NotFoundError>([&]() { (void)(acq.purchase("nope", 1)); });
    assert(acq.history().size() == 1);  // exceptions don't record

    auto res = acq.processBatch({{"R1", 10}, {"R1", 100}, {"B1", 1}, {"zzz", 1}, {"B1", 0}});
    assert(res.size() == 5);
    assert(res[0].approved && res[0].cost == Money::of(150));
    assert(!res[1].approved);  // 1050 > remaining 150
    assert(res[2].approved);
    assert(!res[3].approved && res[3].reason.find("not found") != std::string::npos);
    assert(!res[4].approved);
    assert(acq.totalSpent() == Money::of(450));
    assert(b.spent() == acq.totalSpent());
    assert(c.holdings("R1") == 10 && c.holdings("B1") == 3);
    assert(acq.history().size() == 6);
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
    assert(acq.quote("TB1", 1) == Money::of(100));
    assert(acq.quotePostTax("TB1", 1) == Money::of(110));
    assert(acq.quote("TE1", 1) == Money::of(150));
    assert(acq.quotePostTax("TE1", 1) == Money::of(157, 50));

    // Tax-inclusive costs are recorded and used for budget accounting.
    const auto& printOrder = acq.purchase("TB1", 2);
    assert(printOrder.approved);
    assert(printOrder.cost == Money::of(200));
    assert(printOrder.postTaxCost == Money::of(220));

    const auto& electronicOrder = acq.purchase("TE1", 2);
    assert(electronicOrder.approved);
    assert(electronicOrder.cost == Money::of(250));
    assert(electronicOrder.postTaxCost == Money::of(262, 50));
    assert(acq.totalSpent() == Money::of(482, 50));
    assert(b.spent() == Money::of(482, 50));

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
    assert(!quotaAcq.canPurchase("QB1", 1, &reason));
    assert(!reason.empty());
    auto rejected = quotaAcq.processBatch({{"QB1", 1}});
    assert(rejected.size() == 1);
    assert(!rejected[0].approved);
    assert(rejected[0].cost == Money::of(100));
    assert(rejected[0].postTaxCost == Money::of(110));
    assert(b2.spent() == Money::of(0));

    // Reports contain pre-tax and post-tax order costs and totals.
    std::ostringstream report;
    acq.printReport(report);
    assert(report.str().find("pre-tax") != std::string::npos);
    assert(report.str().find("post-tax") != std::string::npos);
    assert(report.str().find("Total pre-tax: 450.00") != std::string::npos);
    assert(report.str().find("Total post-tax: 482.50") != std::string::npos);

    // Invalid tax rates are rejected.
    assertThrows<std::invalid_argument>([&]() { (void)(acq.setTaxRates({-1, 5})); });
    assertThrows<std::invalid_argument>([&]() { (void)(acq.setTaxRates({5, 101})); });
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

    assert(acq.titleLimit(ResourceCategory::Book).value() == 2);
    assert(acq.titlesPurchased(ResourceCategory::Book) == 0);

    acq.purchase("Q7B1", 3);
    acq.purchase("Q7B1", 1);  // Repeat purchase: same title slot.
    acq.purchase("Q7B2", 1);
    assert(acq.titlesPurchased(ResourceCategory::Book) == 2);
    assert(c.holdings("Q7B1") == 4);

    std::string reason;
    assert(!acq.canPurchase("Q7B3", 1, &reason));
    assert(reason.find("title limit exceeded") != std::string::npos);

    const Money spentBefore = b.spent();
    const int holdingsBefore = c.holdings("Q7B3");
    assertThrows<QuotaExceededError>([&]() { (void)(acq.purchase("Q7B3", 1)); });
    assert(b.spent() == spentBefore);
    assert(c.holdings("Q7B3") == holdingsBefore);

    // A different category has its own independent title limit.
    acq.purchase("Q7E1", 1);
    assert(acq.titlesPurchased(ResourceCategory::EBook) == 1);
    assert(acq.titlesPurchased(ResourceCategory::Book) == 2);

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
    assert(results.size() == 2);
    assert(results[0].approved);
    assert(!results[1].approved);
    assert(batchAcq.titlesPurchased(ResourceCategory::Book) == 1);
    assert(c2.holdings("B2") == 0);

    batchAcq.removeTitleLimit(ResourceCategory::Book);
    assert(!batchAcq.titleLimit(ResourceCategory::Book).has_value());
    assert(batchAcq.canPurchase("B2", 1));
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
    assert(successful.size() == 2);
    assert(successful[0].approved && successful[1].approved);
    assert(b.spent() == Money::of(200));
    assert(c.holdings("AON1") == 1 && c.holdings("AON2") == 1);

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
    assert(rejected.size() == 2);
    assert(!rejected[0].approved && !rejected[1].approved);
    assert(rejected[1].reason.find("overall budget exceeded") !=
          std::string::npos);
    assert(rejected[0].reason.find("batch aborted") != std::string::npos);
    assert(b2.spent() == Money::of(0));
    assert(c2.holdings("AON3") == 0 && c2.holdings("AON4") == 0);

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
    assert(titleRejected.size() == 2);
    assert(!titleRejected[0].approved && !titleRejected[1].approved);
    assert(titleRejected[1].reason.find("title limit exceeded") !=
          std::string::npos);
    assert(b3.spent() == Money::of(0));
    assert(c3.holdings("AON5") == 0 && c3.holdings("AON6") == 0);
    assert(acq3.titlesPurchased(ResourceCategory::Book) == 0);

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
    assert(departmentRejected.size() == 2);
    assert(!departmentRejected[0].approved &&
          !departmentRejected[1].approved);
    assert(departmentRejected[1].reason.find("unknown department") !=
          std::string::npos);
    assert(general.spent() == Money::of(0));
    assert(physics.spent() == Money::of(0));
    assert(c4.holdings("AON7") == 0);

    assert(acq4.processBatch({}, true).empty());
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
    assert(first.postTaxCost == Money::of(220));
    assert(b.spent() == Money::of(220));
    assert(b.usageFor(ResourceCategory::Book).units == 2);
    assert(c.holdings("C1") == 2);
    assert(acq.titlesPurchased(ResourceCategory::Book) == 1);

    // Repeated purchases of a title share the same title-limit slot.
    const auto& second = acq.purchase("C1", 1);
    const int secondOrder = second.orderNo;
    assert(b.spent() == Money::of(330));
    assert(c.holdings("C1") == 3);

    const auto& cancellation = acq.cancel(originalOrder);
    assert(cancellation.type == RecordType::Cancellation);
    assert(cancellation.originalOrderNo == originalOrder);
    assert(cancellation.orderNo != originalOrder);
    assert(cancellation.resourceId == "C1");
    assert(acq.history().size() == 3);
    assert(acq.history()[0].type == RecordType::Purchase);
    assert(acq.history()[0].orderNo == originalOrder);
    assert(c.holdings("C1") == 1);
    assert(b.spent() == Money::of(110));
    assert(b.usageFor(ResourceCategory::Book).units == 1);
    assert(b.usageFor(ResourceCategory::Book).spent == Money::of(110));
    assert(*b.unitsRemaining(ResourceCategory::Book) == 9);
    assert(*b.spendRemaining(ResourceCategory::Book) == Money::of(790));
    assert(acq.totalSpent() == Money::of(110));
    assert(acq.titlesPurchased(ResourceCategory::Book) == 1);

    // Duplicate cancellation and unknown/rejected orders are invalid.
    assertThrows<std::invalid_argument>([&]() { (void)(acq.cancel(originalOrder)); });
    assertThrows<std::invalid_argument>([&]() { (void)(acq.cancel(999)); });
    const auto rejected = acq.processBatch({{"C2", 100}});
    assert(rejected.size() == 1 && !rejected[0].approved);
    assertThrows<std::invalid_argument>([&]() { (void)(acq.cancel(rejected[0].orderNo)); });

    // Cancelling the last active purchase frees the title slot.
    acq.cancel(secondOrder);
    assert(c.holdings("C1") == 0);
    assert(b.spent() == Money::of(0));
    assert(acq.totalSpent() == Money::of(0));
    assert(acq.titlesPurchased(ResourceCategory::Book) == 0);
    assert(acq.canPurchase("C2", 1));

    std::ostringstream report;
    acq.printReport(report);
    assert(report.str().find("CANCELLED") != std::string::npos);
    assert(report.str().find("original order #") != std::string::npos);
    assert(report.str().find("Total spent: 0.00") != std::string::npos);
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

    assert(acq.canPurchase("D1", 2, "Computer Science"));
    assert(acq.canPurchase("D1", 3, "Physics"));
    assert(!acq.canPurchase("D1", 3, "Computer Science"));
    assert(!acq.canPurchase("D1", 1, "Chemistry"));

    const auto& csOrder = acq.purchase("D1", 2, "Computer Science");
    const int csOrderNo = csOrder.orderNo;
    assert(csOrder.department == "Computer Science");
    assert(csBudget.spent() == Money::of(200));
    assert(physicsBudget.spent() == Money::of(0));
    assert(generalBudget.spent() == Money::of(0));
    assert(csBudget.usageFor(ResourceCategory::Book).units == 2);

    const auto batch = acq.processBatch({
        {"D1", 1, "Physics"},
        {"D1", 1, "Chemistry"}
    });
    assert(batch.size() == 2);
    assert(batch[0].approved);
    assert(batch[0].department == "Physics");
    assert(!batch[1].approved);
    assert(batch[1].department == "Chemistry");
    assert(physicsBudget.spent() == Money::of(100));
    assert(generalBudget.spent() == Money::of(0));

    const auto& cancellation = acq.cancel(csOrderNo);
    assert(cancellation.type == RecordType::Cancellation);
    assert(cancellation.department == "Computer Science");
    assert(csBudget.spent() == Money::of(0));
    assert(physicsBudget.spent() == Money::of(100));
    assert(generalBudget.spent() == Money::of(0));
    assert(c.holdings("D1") == 1);

    std::ostringstream report;
    acq.printReport(report);
    assert(report.str().find("Computer Science") != std::string::npos);
    assert(report.str().find("Physics") != std::string::npos);

    assertThrows<std::invalid_argument>([&]() { (void)(acq.addDepartment("", generalBudget)); });
    assertThrows<std::invalid_argument>([&]() { (void)(acq.addDepartment("Physics", generalBudget)); });

    // Legacy purchase calls continue to use the General budget.
    Catalog legacyCatalog;
    legacyCatalog.emplace<Book>(
        "LEGACY", "Legacy Department Book", std::vector<std::string>{"Author"},
        "ISBN-LEGACY", "Press", 2026, Money::of(50));
    Budget legacyBudget(Money::of(200));
    AcquisitionManager legacyAcq(legacyCatalog, legacyBudget);
    const auto& legacyOrder = legacyAcq.purchase("LEGACY", 1);
    assert(legacyOrder.department == "General");
    assert(legacyBudget.spent() == Money::of(50));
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

    assert(acq.vendorOffers("V1").size() == 2);
    assert(acq.quote("V1", 2) == Money::of(150));
    assert(acq.quotePostTax("V1", 2) == Money::of(165));
    assert(acq.canPurchase("V1", 2));

    const auto& order = acq.purchase("V1", 2);
    assert(order.approved);
    assert(order.cost == Money::of(150));
    assert(order.postTaxCost == Money::of(165));
    assert(order.vendor == "Vendor B");
    assert(budget.spent() == Money::of(165));

    std::ostringstream report;
    acq.printReport(report);
    assert(report.str().find("[Vendor: Vendor B]") != std::string::npos);

    const auto& cancellation = acq.cancel(order.orderNo);
    assert(cancellation.vendor == "Vendor B");
    assert(budget.spent() == Money::of(0));

    // A vendor offer preserves hardcover and bulk pricing.
    acq.addVendorOffer("V2", "Paperback Price Vendor", Money::of(50));
    assert(acq.quote("V2", 1) == Money::of(60));
    assert(acq.quote("V2", 10) == Money::of(540));

    // Re-registering a vendor updates its offer instead of duplicating it.
    acq.addVendorOffer("V1", "Vendor B", Money::of(80));
    assert(acq.vendorOffers("V1").size() == 2);
    assert(acq.quote("V1", 1) == Money::of(80));

    assertThrows<std::invalid_argument>([&]() { (void)(acq.addVendorOffer("V1", "", Money::of(1))); });
    assertThrows<std::invalid_argument>([&]() { (void)(acq.addVendorOffer("V1", "Invalid", Money::fromMinor(-1))); });
    assertThrows<NotFoundError>([&]() { (void)(acq.addVendorOffer("MISSING", "Vendor", Money::of(1))); });

    // The selected vendor also applies to batch simulation and purchase records.
    Catalog batchCatalog;
    batchCatalog.emplace<Book>("VB1", "Batch Vendor Book",
                               std::vector<std::string>{"Author"},
                               "ISBN-VB1", "Press", 2026, Money::of(100));
    Budget batchBudget(Money::of(100));
    AcquisitionManager batchAcq(batchCatalog, batchBudget);
    batchAcq.addVendorOffer("VB1", "Low Cost", Money::of(40));
    const auto batch = batchAcq.processBatch({{"VB1", 2}}, true);
    assert(batch.size() == 1 && batch[0].approved);
    assert(batch[0].vendor == "Low Cost");
    assert(batchBudget.spent() == Money::of(80));
    assert(batchCatalog.holdings("VB1") == 2);

    // Rejected sequential requests retain the evaluated vendor and quote.
    const auto rejectedBatch = batchAcq.processBatch({{"VB1", 1}});
    assert(rejectedBatch.size() == 1 && !rejectedBatch[0].approved);
    assert(rejectedBatch[0].cost == Money::of(40));
    assert(rejectedBatch[0].vendor == "Low Cost");
    assert(batchBudget.spent() == Money::of(80));
    assert(batchCatalog.holdings("VB1") == 2);

    // Public alternative-price calculations reject negative prices.
    assertThrows<std::invalid_argument>([&]() { (void)(catalog.get("V2").costForUnitPrice(
                     1, Money::fromMinor(-1))); });

    Journal negativePriceJournal(
        "NEG-J", "Negative Price Test", "ISSN-NEG", 12, "Press", 2026,
        Money::of(10));
    assertThrows<std::invalid_argument>([&]() { (void)(negativePriceJournal.costForUnitPrice(
                     1, Money::fromMinor(-1))); });

    // Existing resources without offers retain their original pricing.
    Catalog legacyCatalog;
    legacyCatalog.emplace<Book>("LEGACY-V", "Legacy Vendor Book",
                                std::vector<std::string>{"Author"},
                                "ISBN-LV", "Press", 2026, Money::of(25));
    Budget legacyBudget(Money::of(100));
    AcquisitionManager legacyAcq(legacyCatalog, legacyBudget);
    assert(legacyAcq.quote("LEGACY-V", 2) == Money::of(50));
    assert(legacyAcq.purchase("LEGACY-V", 2).vendor.empty());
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
    return 0;
}
