// Name: MOHD ALQAMA | Roll No: MT26063

#include "bookmgmt/MT26063_Thesis.h"

#include <ostream>
#include <utility>

namespace bookmgmt {

Thesis::Thesis(std::string id, std::string title,
               std::string university, std::string degree,
               std::string supervisor, std::string publisher,
               int year, Money unitPrice)
    : Resource(std::move(id), std::move(title), std::move(publisher),
               year, unitPrice),
      university_(std::move(university)),
      degree_(std::move(degree)),
      supervisor_(std::move(supervisor)) {}

/*
 * Thesis inherits directly from Resource because it represents an academic
 * work, not necessarily a digitally licensed resource. Its unit price
 * defaults to zero because theses are usually free of cost.
 */

void Thesis::printDetails(std::ostream& os) const {
    os << "  university: " << university_ << "\n"
       << "  degree: " << degree_ << "\n"
       << "  supervisor: " << supervisor_ << "\n";
}

}  // namespace bookmgmt
