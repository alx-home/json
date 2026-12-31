/*
 * SPDX-License-Identifier: (MIT License)
 * Copyright © 2024 Alexandre GARCIN
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and
 * associated documentation files (the "Software"), to deal in the Software without restriction,
 * including without limitation the rights to use, copy, modify, merge, publish, distribute,
 * sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all copies or
 * substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
 * BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 * DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include "js/adapter/Diagnostic.hpp"
#include "js/adapter/Generator.hpp"
#include "js/adapter/IncludeScanner.hpp"
#include "js/adapter/Parser.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <exception>
#include <string>
#include <string_view>
#include <vector>

namespace {

void
Run() {
   using namespace js::adapter;

   {
      auto const parsed =
        Parser{"sample.hpp", "extern template void js::JsonImpl<ns::Message>();"}.Parse();
      assert(parsed.size() == 1);
      assert(parsed.front().type_ == "ns::Message");
      assert(parsed.front().line_ == 1);
   }

   {
      auto const parsed = Parser{"sample.hpp", R"(
         // extern template void js::JsonImpl<commented::Out>();
         constexpr auto text = "extern template void js::JsonImpl<quoted::Out>();";
         extern
         template void js::JsonImpl<deep::Template<one::Type, two::Type>>();
      )"}
                            .Parse();
      assert(parsed.size() == 1);
      assert(parsed.front().type_ == "deep::Template<one::Type, two::Type>");
   }

   {
      auto const parsed =
        Parser{
          "sample.hpp",
          "extern template void js::JsonImpl<alpha::Same>(); extern template void "
          "js::JsonImpl<alpha::Same>();"
        }
          .Parse();
      std::vector<Registration> const registrations = parsed;
      std::string const generated = Generator{std::vector<std::string>{}}.Render(registrations);
      assert(generated.find("template void js::JsonImpl<alpha::Same>();") != std::string::npos);
      assert(
        generated.find("template void js::JsonImpl<alpha::Same>();")
        == generated.rfind("template void js::JsonImpl<alpha::Same>();")
      );
   }

   {
      auto const registrations =
        Parser{
          "sample.hpp",
          "extern template void js::JsonImpl<shard::One>(); extern template void "
          "js::JsonImpl<shard::Two>(); extern template void js::JsonImpl<shard::Three>();"
        }
          .Parse();
      Generator const                generator{std::vector<std::string>{}};
      std::vector<std::string> const shards{
        generator.RenderShard(registrations, 0, 3),
        generator.RenderShard(registrations, 1, 3),
        generator.RenderShard(registrations, 2, 3)
      };
      std::string combined{};
      for (std::string const& shard : shards) {
         combined += shard;
      }
      std::size_t count = 0;
      std::size_t pos   = 0;
      while ((pos = combined.find("template void js::JsonImpl<", pos)) != std::string::npos) {
         ++count;
         pos += 1;
      }
      assert(count == 3);
      assert(
        shards.at(0).find("shard::One") != std::string::npos
        || shards.at(0).find("shard::Two") != std::string::npos
        || shards.at(0).find("shard::Three") != std::string::npos
      );
   }

   {
      bool failed = false;
      try {
         (void)Generator{std::vector<std::string>{}}.RenderShard({}, 1, 1);
      } catch (std::invalid_argument const&) {
         failed = true;
      }
      assert(failed);
   }

   {
      auto const parsed = Parser{"chars.hpp", R"(
         constexpr char quote = '\'';
         constexpr char slash = '\\';
         extern template void js::JsonImpl<after::Chars>();
      )"}
                            .Parse();
      assert(parsed.size() == 1);
      assert(parsed.front().type_ == "after::Chars");
   }

   {
      auto const root = std::filesystem::temp_directory_path() / "alx-home-json-adapter-test";
      std::filesystem::create_directories(root / "sub");
      {
         std::ofstream out{root / "sub" / "decl.hpp"};
         out << "extern template void js::JsonImpl<included::Type>();\n";
      }
      {
         std::ofstream out{root / "source.cpp"};
         out << "#include \"sub/decl.hpp\"\n";
      }

      IncludeScanner const           scanner{{root.string()}};
      std::vector<std::string> const files = scanner.Collect((root / "source.cpp").string());
      assert(files.size() == 2);
      assert(files.at(1).find("decl.hpp") != std::string::npos);
      std::filesystem::remove_all(root);
   }

   {
      bool failed = false;
      try {
         (void)Parser{"bad.hpp", "extern template void js::JsonImpl<Broken>;"}.Parse();
      } catch (ParseError const& error) {
         failed = true;
         assert(error.Line() == 1);
      }
      assert(failed);
   }
}

}  // namespace

int
main() {
   try {
      Run();
   } catch (std::exception const&) {
      return 1;
   }

   return 0;
}
