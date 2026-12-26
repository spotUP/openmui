#ifndef MENUTEXTS_H
#define MENUTEXTS_H

/* OpenMUI: the translated texts of a class's context menu.
 *
 * Upstream links the settings class's whole catalog source (some 150 texts,
 * the help page among them) into NList.mcc and NListtree.mcc and opens
 * locale.library and the catalog when the class is loaded. The classes need
 * five texts each, and only when somebody opens the menu: they are here, by
 * the number they have in the catalog, and the catalog is opened for the
 * first of them. A catalog without a text gives the English one.
 *
 * Included once, by the file that makes the menu, with MENUTEXTS_CATALOG
 * the catalog's name. */

#include <libraries/locale.h>
#include <proto/exec.h>
#include <proto/locale.h>

struct LocaleBase *LocaleBase = NULL;
static struct Catalog *menuCatalog = NULL;

static const char *tr(LONG id, const char *text)
{
  if(LocaleBase == NULL && (LocaleBase = (struct LocaleBase *)OpenLibrary("locale.library", 38)) != NULL)
    menuCatalog = OpenCatalogA(NULL, (STRPTR)MENUTEXTS_CATALOG, NULL);

  if(menuCatalog != NULL)
    text = (const char *)GetCatalogStr(menuCatalog, id, (STRPTR)text);

  return text;
}

/* called when the class is removed from memory */
void CloseMenuTexts(void)
{
  if(LocaleBase != NULL)
  {
    CloseCatalog(menuCatalog);
    menuCatalog = NULL;
    CloseLibrary((struct Library *)LocaleBase);
    LocaleBase = NULL;
  }
}

#endif /* MENUTEXTS_H */
