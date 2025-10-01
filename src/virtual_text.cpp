module;

#include <string>
#include <cstdint>
#include <cassert>
#include <algorithm>
#include <concepts>
#include <vector>

export module virtual_text;
import folding;

export enum class style {
  Normal,
  FoldHighlight,
  SearchHighlight
};

export class virtual_text {
public:
  std::string text;
  folding::location start;
  folding::location end;
  bool is_ghost; // does this text actually exist in the source text?
  style text_style;

  virtual_text(std::string text, folding::location start, folding::location end,
               bool is_ghost = false, style style = style::Normal)
      : text(std::move(text)), start(start), end(end), is_ghost(is_ghost),
        text_style(style) {}

  // split this virtual text into two parts such that
  // the first part's text has length at most first_length.
  // the first half's end and the second half's start take
  // the line numbers of the start and end, respectively.
  std::pair<virtual_text, virtual_text> split_at(uint32_t first_length) const {
    assert(text.size() >= first_length);
    auto first_text = text.substr(0, first_length);
    auto second_text = text.substr(first_length);
    auto first_location_end = folding::location(start.line_number, start.byte_offset + first_length - 1);
    auto second_location_start = folding::location(end.line_number, start.byte_offset + first_length);
    auto first_half = virtual_text(first_text, start, first_location_end, is_ghost, text_style);
    auto second_half = virtual_text(second_text, second_location_start, end, is_ghost, text_style);
    return std::pair{
      first_half, second_half
    };
  }

  std::pair<virtual_text, virtual_text> split_location(folding::location loc) const {
    assert(start.byte_offset <= loc.byte_offset && loc.byte_offset <= end.byte_offset);
    return split_at(loc.byte_offset - start.byte_offset + 1);
  }

  size_t length_without_endlines() {
    return text.size() - std::ranges::count(text, '\n');
  }

  size_t length() {
    return text.size();
  }

  virtual_text with_style(style s) const {
    return virtual_text(text, start, end, is_ghost, s); 
  }
};

// invariant: linebreaks in chunks passed to this function are only present in the ending of the chunk.
export std::vector<std::vector<virtual_text>> apply_word_wrap(std::vector<virtual_text> chunks, uint32_t width) {
  std::vector<std::vector<virtual_text>> result{std::vector<virtual_text>{}};
  uint32_t current_line_width = 0;
  bool next_on_newline = false; 

  for (auto &chunk : chunks) {
    if (next_on_newline) {
      result.emplace_back();
      current_line_width = 0;
      next_on_newline = false;
    }

    auto current_chunk = chunk;
    // wrap the current chunk, if needed
    while (current_line_width + current_chunk.length_without_endlines() > width) {
      auto [on_current_line, on_next_lines] = current_chunk.split_at(width - current_line_width);
      result.back().push_back(on_current_line);
      result.emplace_back();
      current_chunk = on_next_lines; 
      current_line_width = 0;
    }
    // add the left over chunk
    result.back().push_back(current_chunk);
    current_line_width += current_chunk.length_without_endlines();
    // put the next chunk on a newline if the current one ends in a newline
    // TODO formalize this into some field like virtual_text::force_newline_after
    if (current_chunk.text.back() == '\n') {
      next_on_newline = true;
    }
  }
  
  return result;
}

export template<std::invocable<style> F>
std::vector<virtual_text> apply_style(std::vector<virtual_text> chunks, F &&style_setter, folding::location start, folding::location end) {
  std::vector<virtual_text> styled;

  for (const auto& chunk : chunks) {
    if (start.byte_offset <= chunk.end.byte_offset || chunk.start.byte_offset <= end.byte_offset) {
      auto new_style = style_setter(chunk.text_style);
      auto start_split_location = std::max(chunk.start, start);
      auto end_split_location = std::min(chunk.end, end);
      auto after_end_split_loc = folding::location(end_split_location.line_number, end_split_location.byte_offset + 1);
      auto [before_applied, next_chunk] = chunk.split_location(start_split_location);
      auto [to_apply, after_applied] = next_chunk.split_location(after_end_split_loc);
      if (before_applied.length() > 0) styled.push_back(before_applied);
      if (to_apply.length() > 0) styled.push_back(to_apply.with_style(new_style));
      if (after_applied.length() > 0) styled.push_back(after_applied);
    }
  }

  return styled;
}
