/**
 * @file location.c
 */

#include "location.h"

#include <stdio.h>
#include <string.h>

#include "cJSON.h"
#include "location_config.h"

#define IP_API_PATH "/json/?fields=status,message,city,regionName,lat,lon,timezone,query"

void location_set_default(location_t * loc)
{
    memset(loc, 0, sizeof *loc);
    snprintf(loc->city, sizeof loc->city, "%s", LOCATION_DEFAULT_CITY);
    snprintf(loc->timezone, sizeof loc->timezone, "%s", LOCATION_DEFAULT_TIMEZONE);
    loc->latitude = LOCATION_LATITUDE;
    loc->longitude = LOCATION_LONGITUDE;
}

const char * location_ip_api_path(void)
{
    return IP_API_PATH;
}

/* Only a successful reply with coordinates replaces the location, so a failed
 * lookup leaves the fallback in place. */
bool location_parse_ip_api(const char * json, location_t * out)
{
    cJSON * root = cJSON_Parse(json);
    if(root == NULL) return false;

    bool ok = false;
    const cJSON * status = cJSON_GetObjectItemCaseSensitive(root, "status");
    const cJSON * lat = cJSON_GetObjectItemCaseSensitive(root, "lat");
    const cJSON * lon = cJSON_GetObjectItemCaseSensitive(root, "lon");
    const cJSON * city = cJSON_GetObjectItemCaseSensitive(root, "city");
    const cJSON * zone = cJSON_GetObjectItemCaseSensitive(root, "timezone");

    if(!cJSON_IsString(status) || strcmp(status->valuestring, "success") != 0) goto done;
    if(!cJSON_IsNumber(lat) || !cJSON_IsNumber(lon)) goto done;

    location_t loc;
    memset(&loc, 0, sizeof loc);
    loc.latitude = lat->valuedouble;
    loc.longitude = lon->valuedouble;
    if(cJSON_IsString(city)) snprintf(loc.city, sizeof loc.city, "%s", city->valuestring);
    if(cJSON_IsString(zone)) snprintf(loc.timezone, sizeof loc.timezone, "%s", zone->valuestring);

    *out = loc;
    ok = true;

done:
    cJSON_Delete(root);
    return ok;
}
