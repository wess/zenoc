#!/bin/bash

# Version management script for Zenoc
# This script helps manage version numbers across the project

set -e

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
VERSION_FILE="$PROJECT_ROOT/VERSION"

# Colors for output
BOLD='\033[1m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Function to get current version
get_version() {
    if [ -f "$VERSION_FILE" ]; then
        cat "$VERSION_FILE"
    else
        echo "0.0.1"
    fi
}

# Function to validate semantic version
validate_version() {
    if [[ ! "$1" =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[a-zA-Z0-9\.]+)?$ ]]; then
        echo "Error: Invalid version format. Use semantic versioning (e.g., 1.2.3 or 1.2.3-alpha.1)"
        exit 1
    fi
}

# Function to bump version
bump_version() {
    local current=$(get_version)
    local type=$1
    
    # Parse current version
    IFS='.' read -r major minor patch <<< "${current%%-*}"
    
    case $type in
        major)
            major=$((major + 1))
            minor=0
            patch=0
            ;;
        minor)
            minor=$((minor + 1))
            patch=0
            ;;
        patch)
            patch=$((patch + 1))
            ;;
        *)
            echo "Error: Unknown bump type. Use major, minor, or patch"
            exit 1
            ;;
    esac
    
    echo "$major.$minor.$patch"
}

# Function to set version
set_version() {
    local new_version=$1
    validate_version "$new_version"
    
    echo "$new_version" > "$VERSION_FILE"
    echo -e "${GREEN}✓${NC} Version updated to ${BOLD}$new_version${NC}"
    
    # Show files that may need manual updates
    echo -e "\n${YELLOW}Don't forget to update:${NC}"
    echo "  • CHANGELOG.md - Add release notes for v$new_version"
    echo "  • README.md - Update version badge if present"
    echo "  • docs/ - Update any version references in documentation"
    
    # Rebuild to include new version
    echo -e "\n${YELLOW}Rebuilding with new version...${NC}"
    cd "$PROJECT_ROOT"
    make clean && make
    
    # Test version output
    echo -e "\n${GREEN}Testing version output:${NC}"
    ./build/zeno --version
}

# Function to create git tag
create_tag() {
    local version=$(get_version)
    local tag="v$version"
    
    echo -e "Creating git tag ${BOLD}$tag${NC}"
    
    # Check if tag already exists
    if git rev-parse "$tag" >/dev/null 2>&1; then
        echo "Error: Tag $tag already exists"
        exit 1
    fi
    
    # Create annotated tag
    git tag -a "$tag" -m "Release version $version"
    echo -e "${GREEN}✓${NC} Tag $tag created"
    echo -e "\nTo push the tag: ${BOLD}git push origin $tag${NC}"
}

# Main script
case ${1:-} in
    get|show|current)
        echo "$(get_version)"
        ;;
    
    set)
        if [ -z "$2" ]; then
            echo "Usage: $0 set <version>"
            exit 1
        fi
        set_version "$2"
        ;;
    
    bump)
        if [ -z "$2" ]; then
            echo "Usage: $0 bump <major|minor|patch>"
            exit 1
        fi
        new_version=$(bump_version "$2")
        set_version "$new_version"
        ;;
    
    tag)
        create_tag
        ;;
    
    help|--help|-h)
        echo "Zenoc Version Management"
        echo ""
        echo "Usage: $0 <command> [args]"
        echo ""
        echo "Commands:"
        echo "  get, show, current    Show current version"
        echo "  set <version>         Set version (e.g., 1.2.3)"
        echo "  bump <type>           Bump version (major, minor, or patch)"
        echo "  tag                   Create git tag for current version"
        echo "  help                  Show this help message"
        echo ""
        echo "Examples:"
        echo "  $0 get                    # Show current version"
        echo "  $0 set 0.1.0              # Set version to 0.1.0"
        echo "  $0 bump minor             # Bump minor version (0.0.1 -> 0.1.0)"
        echo "  $0 tag                    # Create git tag v0.1.0"
        ;;
    
    *)
        current=$(get_version)
        echo -e "Current version: ${BOLD}$current${NC}"
        echo ""
        echo "Use '$0 help' for usage information"
        ;;
esac