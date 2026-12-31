/* SPDX-License-Identifier: MIT */
#include "js/adapter/Application.hpp"

int
main(int argc, char** argv) {
   return js::adapter::Application{}.Run(argc, argv);
}
